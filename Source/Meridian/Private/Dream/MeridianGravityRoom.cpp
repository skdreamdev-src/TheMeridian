#include "Dream/MeridianGravityRoom.h"
#include "Audio/MeridianAudioSubsystem.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/MeridianProfileAccess.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Game/MeridianCharacter.h"
#include "Game/MeridianFeedbackSubsystem.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Meridian.h"
#include "Stealth/MeridianNetworkActors.h"
#include "UObject/ConstructorHelpers.h"
#include "World/MeridianWorldStateSubsystem.h"

namespace
{
	AMeridianCharacter* GravityPlayer(const UObject* Context)
	{
		const UWorld* World = Context ? Context->GetWorld() : nullptr;
		const APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
		return Player ? Cast<AMeridianCharacter>(Player->GetPawn()) : nullptr;
	}

	void GravityMessage(const AActor* Actor, const FText& Message, float Seconds = 4.0f)
	{
		const UGameInstance* GameInstance = Actor ? Actor->GetGameInstance() : nullptr;
		if (UMeridianFeedbackSubsystem* Feedback = GameInstance && !Message.IsEmpty() ? GameInstance->GetSubsystem<UMeridianFeedbackSubsystem>() : nullptr)
		{
			Feedback->PushMessage(Message, EMeridianFeedbackKind::Info, Seconds);
		}
	}

	void GravityCue(const AActor* Actor, const TSoftObjectPtr<USoundBase>& Sound)
	{
		const UGameInstance* GameInstance = Actor ? Actor->GetGameInstance() : nullptr;
		if (UMeridianAudioSubsystem* Audio = GameInstance && !Sound.IsNull() ? GameInstance->GetSubsystem<UMeridianAudioSubsystem>() : nullptr)
		{
			Audio->PlayOneShot(Sound, EMeridianAudioBus::Sfx);
		}
	}
}

// -------------------------------------------------------------------------------------------------
// Rules

namespace MeridianGravity
{
	FRotator ToGravityRelative(const FRotator& WorldRotation, const FVector& Gravity)
	{
		if (Gravity.Equals(FVector::DownVector))
		{
			return WorldRotation;
		}
		const FQuat ToDefault = FQuat::FindBetweenNormals(Gravity.GetSafeNormal(), FVector::DownVector);
		return (ToDefault * WorldRotation.Quaternion()).Rotator();
	}

	FRotator ToWorld(const FRotator& GravityRelative, const FVector& Gravity)
	{
		if (Gravity.Equals(FVector::DownVector))
		{
			return GravityRelative;
		}
		const FQuat FromDefault = FQuat::FindBetweenNormals(FVector::DownVector, Gravity.GetSafeNormal());
		return (FromDefault * GravityRelative.Quaternion()).Rotator();
	}

	FVector Blend(const FVector& From, const FVector& To, float Alpha, const FVector& RollAxis)
	{
		const FVector A = From.GetSafeNormal();
		const FVector B = To.GetSafeNormal();
		const float T = FMath::Clamp(Alpha, 0.0f, 1.0f);
		const float Cos = FMath::Clamp(static_cast<float>(FVector::DotProduct(A, B)), -1.0f, 1.0f);
		const float Angle = FMath::RadiansToDegrees(FMath::Acos(Cos));
		if (Angle < KINDA_SMALL_NUMBER)
		{
			return B;
		}
		FVector Axis = FVector::CrossProduct(A, B);
		if (Axis.SizeSquared() < 1.0e-6)
		{
			// Opposite directions: turn about the view's forward (a roll), made perpendicular to gravity.
			Axis = FVector::VectorPlaneProject(RollAxis, A);
			if (Axis.SizeSquared() < 1.0e-6)
			{
				Axis = FVector::VectorPlaneProject(FVector::ForwardVector, A);
			}
		}
		return A.RotateAngleAxis(Angle * T, Axis.GetSafeNormal()).GetSafeNormal();
	}
}

namespace MeridianTrial
{
	float LimitFor(float BaseSeconds, EMeridianTimingAssist Assist)
	{
		switch (Assist)
		{
		case EMeridianTimingAssist::Relaxed:
			return BaseSeconds * 1.5f;
		case EMeridianTimingAssist::Untimed:
			return 0.0f;
		default:
			return BaseSeconds;
		}
	}

	int32 ToTenths(float Seconds)
	{
		return FMath::Max(1, FMath::CeilToInt(Seconds * 10.0f - KINDA_SMALL_NUMBER));
	}
}

// -------------------------------------------------------------------------------------------------
// Gravity plate

AMeridianGravityPlate::AMeridianGravityPlate()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.05f;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (Cube.Succeeded())
	{
		Mesh->SetStaticMesh(Cube.Object);
	}
	Mesh->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName); // a painted ring on the surface, not a step
}

void AMeridianGravityPlate::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AMeridianCharacter* Player = GravityPlayer(this);
	if (!Player || Player->IsInVehicle() || !Player->GetCharacterMovement()->IsMovingOnGround())
	{
		return;
	}
	const FVector Target = NewGravity.GetSafeNormal();
	if (Player->GetGravityTarget().Equals(Target, 0.01f))
	{
		return; // already falling that way
	}
	const FVector Offset = Player->GetActorLocation() - GetActorLocation();
	const FVector Normal = -Target; // the plate faces away from where it sends you
	const float Along = FMath::Abs(static_cast<float>(FVector::DotProduct(Offset, Normal)));
	const float Across = FVector::VectorPlaneProject(Offset, Normal).Size();
	if (Across > Radius || Along > 200.0f)
	{
		return;
	}
	++Turns;
	UE_LOG(LogMeridian, Log, TEXT("Gravity: %s turned the player's gravity to (%.0f, %.0f, %.0f)"), *GetName(), Target.X, Target.Y, Target.Z);
	Player->TurnGravity(Target);
	GravityMessage(this, TurnMessage);
	GravityCue(this, TurnSound);
}

// -------------------------------------------------------------------------------------------------
// Room bounds

AMeridianGravityRoom::AMeridianGravityRoom()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.1f;
	Bounds = CreateDefaultSubobject<UBoxComponent>(TEXT("Bounds"));
	SetRootComponent(Bounds);
	Bounds->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	Bounds->SetBoxExtent(FVector(500.0f));
}

bool AMeridianGravityRoom::Contains(const FVector& Location) const
{
	const FVector Local = GetActorTransform().InverseTransformPosition(Location);
	const FVector Extent = Bounds->GetUnscaledBoxExtent();
	return FMath::Abs(Local.X) <= Extent.X && FMath::Abs(Local.Y) <= Extent.Y && FMath::Abs(Local.Z) <= Extent.Z;
}

void AMeridianGravityRoom::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AMeridianCharacter* Player = GravityPlayer(this);
	if (!Player || !Player->HasTurnedGravity() || Contains(Player->GetActorLocation()))
	{
		return;
	}
	// Fell "up" out of the room (or walked out on the ceiling): back to the door the right way up.
	++Resets;
	Player->ResetGravity();
	MeridianNetwork::RecoverPlayer(this, ResetLocation, ResetYaw);
	GravityMessage(this, ResetMessage, 5.0f);
}

// -------------------------------------------------------------------------------------------------
// Time trial

AMeridianTimeTrial::AMeridianTimeTrial()
{
	PrimaryActorTick.bCanEverTick = true;
	Prompt.ActionText = NSLOCTEXT("Meridian", "StartTrial", "Start the trial");
	Prompt.TargetName = NSLOCTEXT("Meridian", "TrialPlinth", "Trial plinth");
}

float AMeridianTimeTrial::GetElapsed() const
{
	return bRunning && GetWorld() ? static_cast<float>(GetWorld()->GetTimeSeconds() - StartTime) : LastTime;
}

FMeridianResult AMeridianTimeTrial::Interact_Implementation(AActor* Interactor)
{
	AMeridianCharacter* Player = Cast<AMeridianCharacter>(Interactor);
	if (!Player || GateCentres.Num() == 0 || GateCentres.Num() != GateExtents.Num())
	{
		return FMeridianResult::Fail(EMeridianReason::InteractionRejected, TEXT("trial not set up"));
	}
	const FMeridianSaveData* Profile = MeridianProfile::GetActive(this);
	const EMeridianTimingAssist Assist = Profile ? Profile->Settings.Accessibility.TimingAssist : EMeridianTimingAssist::Standard;
	Limit = MeridianTrial::LimitFor(BaseTimeLimitSeconds, Assist);
	Player->ResetGravity();
	MeridianNetwork::RecoverPlayer(this, StartLocation, StartYaw);
	bRunning = true;
	NextGate = 0;
	StartTime = GetWorld()->GetTimeSeconds();
	GravityMessage(this, Limit > 0.0f
		? FText::Format(NSLOCTEXT("Meridian", "TrialGo", "The trial begins: {0} gates, {1} seconds. Go!"), FText::AsNumber(GateCentres.Num()),
			FText::AsNumber(FMath::RoundToInt(Limit)))
		: FText::Format(NSLOCTEXT("Meridian", "TrialGoUntimed", "The trial begins: {0} gates, untimed. Take the route at your own pace."), FText::AsNumber(GateCentres.Num())),
		5.0f);
	GravityCue(this, GateSound);
	return FMeridianResult::Ok();
}

void AMeridianTimeTrial::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bRunning)
	{
		return;
	}
	const AMeridianCharacter* Player = GravityPlayer(this);
	if (!Player)
	{
		return;
	}
	if (Limit > 0.0f && GetElapsed() > Limit)
	{
		TimeOut();
		return;
	}
	const FVector Where = Player->GetActorLocation();
	const FBox Gate = FBox::BuildAABB(GateCentres[NextGate], GateExtents[NextGate]);
	if (!Gate.IsInside(Where))
	{
		return;
	}
	++NextGate;
	if (NextGate >= GateCentres.Num())
	{
		Finish();
		return;
	}
	GravityCue(this, GateSound);
	GravityMessage(this, FText::Format(NSLOCTEXT("Meridian", "TrialGate", "Gate {0} of {1}: {2} s"), FText::AsNumber(NextGate),
		FText::AsNumber(GateCentres.Num()), FText::AsNumber(FMath::RoundToInt(GetElapsed() * 10.0f) / 10.0f)), 2.0f);
}

void AMeridianTimeTrial::Finish()
{
	LastTime = static_cast<float>(GetWorld()->GetTimeSeconds() - StartTime);
	bRunning = false;
	++Finishes;
	const int32 Tenths = MeridianTrial::ToTenths(LastTime);
	bool bBest = false;
	if (!BestTimeKey.IsNone())
	{
		UMeridianWorldStateSubsystem* State = GetGameInstance()->GetSubsystem<UMeridianWorldStateSubsystem>();
		int32 Best = 0;
		State->GetInt(BestTimeKey, Best);
		if (Best <= 0 || Tenths < Best)
		{
			bBest = State->SetInt(BestTimeKey, Tenths).IsOk();
		}
	}
	UE_LOG(LogMeridian, Log, TEXT("Trial: %s finished in %.1f s (limit %.1f)"), *GetName(), LastTime, Limit);
	GravityCue(this, FinishSound);
	GravityMessage(this, FText::Format(NSLOCTEXT("Meridian", "TrialDone", "Trial complete: {0} s.{1}"), FText::AsNumber(Tenths / 10.0f),
		bBest ? NSLOCTEXT("Meridian", "TrialBest", " Your best time.") : FText::GetEmpty()), 6.0f);
	MeridianActions::ExecuteAll(RewardActions, {}, FText::GetEmpty(), this);
}

void AMeridianTimeTrial::TimeOut()
{
	bRunning = false;
	++Timeouts;
	LastTime = Limit;
	if (AMeridianCharacter* Player = GravityPlayer(this))
	{
		Player->ResetGravity();
	}
	MeridianNetwork::RecoverPlayer(this, StartLocation, StartYaw);
	GravityMessage(this, NSLOCTEXT("Meridian", "TrialTimeout", "Time. The room settles and sets you back at the start. Try again from the plinth (Timed challenges can be relaxed in Settings)."), 6.0f);
}

FText AMeridianTimeTrial::GetStatusText() const
{
	if (!bRunning)
	{
		return FText::GetEmpty();
	}
	return Limit > 0.0f
		? FText::Format(NSLOCTEXT("Meridian", "TrialStatus", "Trial: {0} s of {1}, gate {2} of {3}"), FText::AsNumber(FMath::RoundToInt(GetElapsed() * 10.0f) / 10.0f),
			FText::AsNumber(FMath::RoundToInt(Limit)), FText::AsNumber(NextGate + 1), FText::AsNumber(GateCentres.Num()))
		: FText::Format(NSLOCTEXT("Meridian", "TrialStatusUntimed", "Trial: {0} s (untimed), gate {1} of {2}"), FText::AsNumber(FMath::RoundToInt(GetElapsed() * 10.0f) / 10.0f),
			FText::AsNumber(NextGate + 1), FText::AsNumber(GateCentres.Num()));
}
