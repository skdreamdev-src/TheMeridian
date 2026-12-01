#include "Dive/MeridianDiveActors.h"
#include "Ability/MeridianAbilityEvents.h"
#include "Audio/MeridianAudioSubsystem.h"
#include "Components/BoxComponent.h"
#include "Components/ShapeComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/MeridianGameplayTags.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Game/MeridianCharacter.h"
#include "Game/MeridianFeedbackSubsystem.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Meridian.h"
#include "Stealth/MeridianNetworkActors.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	void DiveMessage(const UObject* WorldContext, const FText& Message, EMeridianFeedbackKind Kind = EMeridianFeedbackKind::Info, float Seconds = 4.0f)
	{
		const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
		const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
		if (UMeridianFeedbackSubsystem* Feedback = GameInstance ? GameInstance->GetSubsystem<UMeridianFeedbackSubsystem>() : nullptr)
		{
			Feedback->PushMessage(Message, Kind, Seconds);
		}
	}
}

// -------------------------------------------------------------------------------------------------
// Water and air

AMeridianWaterVolume::AMeridianWaterVolume()
{
	if (UShapeComponent* Shape = GetCollisionComponent())
	{
		Shape->SetCollisionProfileName(TEXT("Trigger"));
	}
}

void AMeridianWaterVolume::BeginPlay()
{
	Super::BeginPlay();
	if (UMeridianDiveSubsystem* Dive = GetWorld()->GetSubsystem<UMeridianDiveSubsystem>())
	{
		Dive->RegisterWater(this);
	}
}

void AMeridianWaterVolume::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UMeridianDiveSubsystem* Dive = GetWorld()->GetSubsystem<UMeridianDiveSubsystem>())
	{
		Dive->UnregisterWater(this);
	}
	Super::EndPlay(Reason);
}

bool AMeridianWaterVolume::Contains(const FVector& Location) const
{
	const UBoxComponent* Box = Cast<UBoxComponent>(GetCollisionComponent());
	if (!Box)
	{
		return false;
	}
	const FVector Local = GetActorTransform().InverseTransformPosition(Location);
	const FVector Extent = Box->GetUnscaledBoxExtent();
	return FMath::Abs(Local.X) <= Extent.X && FMath::Abs(Local.Y) <= Extent.Y && FMath::Abs(Local.Z) <= Extent.Z;
}

AMeridianAirStation::AMeridianAirStation()
{
	Prompt.ActionText = NSLOCTEXT("Meridian", "Refill", "Refill");
	Prompt.TargetName = NSLOCTEXT("Meridian", "AirStation", "Air station");
}

void AMeridianAirStation::BeginPlay()
{
	Super::BeginPlay();
	if (UMeridianDiveSubsystem* Dive = GetWorld()->GetSubsystem<UMeridianDiveSubsystem>())
	{
		Dive->RegisterAir(this);
	}
}

void AMeridianAirStation::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UMeridianDiveSubsystem* Dive = GetWorld()->GetSubsystem<UMeridianDiveSubsystem>())
	{
		Dive->UnregisterAir(this);
	}
	Super::EndPlay(Reason);
}

FMeridianResult AMeridianAirStation::Interact_Implementation(AActor* Interactor)
{
	if (UMeridianDiveSubsystem* Dive = GetWorld()->GetSubsystem<UMeridianDiveSubsystem>())
	{
		Dive->Refill();
	}
	DiveMessage(this, NSLOCTEXT("Meridian", "AirFull", "Air full."));
	return MeridianActions::ExecuteAll(Actions, Conditions, ConditionFailedMessage, this);
}

// -------------------------------------------------------------------------------------------------
// Sonar

namespace MeridianSonar
{
	bool PulseReaches(const AActor* User, const AActor* Target, float& OutDistance)
	{
		if (!User || !Target)
		{
			return false;
		}
		const FVector Eye = User->GetActorLocation() + FVector(0, 0, 60);
		const FVector ToTarget = Target->GetActorLocation() - Eye;
		OutDistance = ToTarget.Size();
		if (OutDistance > PulseRange)
		{
			return false;
		}
		const APawn* Pawn = Cast<APawn>(User);
		const FVector Facing = Pawn && Pawn->GetController() ? Pawn->GetController()->GetControlRotation().Vector() : User->GetActorForwardVector();
		if (FVector::DotProduct(ToTarget.GetSafeNormal(), Facing.GetSafeNormal()) < FMath::Cos(FMath::DegreesToRadians(PulseHalfAngleDegrees)))
		{
			return false;
		}
		FCollisionQueryParams Query(SCENE_QUERY_STAT(MeridianSonar), false, User);
		FHitResult Hit;
		return !User->GetWorld()->LineTraceSingleByChannel(Hit, Eye, Target->GetActorLocation(), ECC_Visibility, Query) || Hit.GetActor() == Target;
	}

	FText DescribeReturn(EMeridianSonarKind Kind, const FText& Description, float DistanceCm)
	{
		const FText KindText = Kind == EMeridianSonarKind::Structure ? NSLOCTEXT("Meridian", "SonarHard", "hard structure")
			: Kind == EMeridianSonarKind::Creature ? NSLOCTEXT("Meridian", "SonarMoving", "moving creature") : NSLOCTEXT("Meridian", "SonarClutter", "clutter");
		return FText::Format(NSLOCTEXT("Meridian", "SonarReturn", "Sonar: {0}, {1} m. {2}"), KindText, FText::AsNumber(FMath::RoundToInt(DistanceCm / 100.0f)), Description);
	}
}

AMeridianSonarTarget::AMeridianSonarTarget()
{
	PrimaryActorTick.bCanEverTick = false;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	Mesh->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (Cube.Succeeded())
	{
		Mesh->SetStaticMesh(Cube.Object);
	}
}

void AMeridianSonarTarget::BeginPlay()
{
	Super::BeginPlay();
	if (UMeridianAbilityEventSubsystem* Events = GetWorld()->GetSubsystem<UMeridianAbilityEventSubsystem>())
	{
		AbilityHandle = Events->OnAbilityUsed.AddUObject(this, &AMeridianSonarTarget::HandleWorldAbility);
	}
}

void AMeridianSonarTarget::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UMeridianAbilityEventSubsystem* Events = GetWorld()->GetSubsystem<UMeridianAbilityEventSubsystem>())
	{
		Events->OnAbilityUsed.Remove(AbilityHandle);
	}
	Super::EndPlay(Reason);
}

void AMeridianSonarTarget::HandleWorldAbility(FGameplayTag AbilityId, AActor* User, AActor* Target)
{
	float Distance = 0.0f;
	if (AbilityId != MeridianTags::Ability_EchoPulse || !MeridianSonar::PulseReaches(User, this, Distance))
	{
		return;
	}
	DiveMessage(this, MeridianSonar::DescribeReturn(Kind, Description, Distance));
	if (!bRevealed)
	{
		bRevealed = true;
		MeridianActions::ExecuteAll(RevealActions, {}, FText::GetEmpty(), this);
	}
}

// -------------------------------------------------------------------------------------------------
// Diver

TStatId UMeridianDiveSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UMeridianDiveSubsystem, STATGROUP_Tickables);
}

void UMeridianDiveSubsystem::Recover(const AMeridianWaterVolume* Water, const FText& Message)
{
	++Recoveries;
	DiveMessage(this, Message, EMeridianFeedbackKind::Info, 6.0f);
	if (Water && !Water->RecoveryLocation.IsNearlyZero())
	{
		MeridianNetwork::RecoverPlayer(this, Water->RecoveryLocation, Water->RecoveryYaw);
	}
	MeridianDive::Refill(State, Params);
}

AMeridianWaterVolume* UMeridianDiveSubsystem::WaterAt(const FVector& Location) const
{
	for (const TWeakObjectPtr<AMeridianWaterVolume>& Candidate : Waters)
	{
		if (Candidate.IsValid() && Candidate->Contains(Location))
		{
			return Candidate.Get();
		}
	}
	return nullptr;
}

void UMeridianDiveSubsystem::Tick(float DeltaTime)
{
	if (!bInitialised)
	{
		bInitialised = true;
		MeridianDive::Refill(State, Params);
	}
	if (Waters.Num() == 0)
	{
		return;
	}
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	const APawn* Pawn = Player ? Player->GetPawn() : nullptr;
	if (!Pawn)
	{
		return;
	}
	const FVector Location = Pawn->GetActorLocation();
	AMeridianWaterVolume* Water = WaterAt(Location);
	// Breathing air: inside a vehicle (the submersible cabin is dry and pressurised) or floating with the head above
	// the surface (a swimmer at the top refills, as on the dock).
	constexpr float HeadAboveCentre = 70.0f;
	const AMeridianCharacter* Character = Cast<AMeridianCharacter>(Pawn);
	if (Water && ((Character && Character->IsInVehicle()) || Location.Z + HeadAboveCentre > Water->SurfaceZ))
	{
		Water = nullptr;
	}
	bool bAtAir = false;
	for (const TWeakObjectPtr<AMeridianAirStation>& Air : AirStations)
	{
		bAtAir |= Air.IsValid() && FVector::Dist(Air->GetActorLocation(), Location) <= Air->Radius;
	}

	// The underwater mix follows the diver in and out of the water.
	if (Water != CurrentWater.Get())
	{
		UMeridianAudioSubsystem* Audio = GetWorld()->GetGameInstance()->GetSubsystem<UMeridianAudioSubsystem>();
		if (Water && !Water->UnderwaterAudioStateId.IsNone())
		{
			Audio->SetAudioState(Water->UnderwaterAudioStateId);
		}
		else if (!Water)
		{
			// Leaving the water: back to the world's own state.
			if (const UMeridianAudioStateDefinition* Current = Audio->FindAudioState(Audio->GetCurrentStateId()); Current && !Current->bWorldDefault)
			{
				Audio->EnterWorld(Current->WorldId);
			}
		}
		CurrentWater = Water;
	}

	const float Depth = Water ? (Water->SurfaceZ - Location.Z) / 100.0f : 0.0f;
	switch (MeridianDive::Update(State, Water != nullptr, Depth, bAtAir, DeltaTime, Params))
	{
	case EMeridianDiveEvent::OxygenHalf:
		DiveMessage(this, NSLOCTEXT("Meridian", "AirHalf", "Air at half. Plan your way back to an air station."));
		break;
	case EMeridianDiveEvent::OxygenLow:
		DiveMessage(this, NSLOCTEXT("Meridian", "AirLow", "Air low: a quarter left. Head for air now."), EMeridianFeedbackKind::Refusal);
		break;
	case EMeridianDiveEvent::OxygenCritical:
		DiveMessage(this, NSLOCTEXT("Meridian", "AirCritical", "Air critical! Reserve valve open."), EMeridianFeedbackKind::Refusal, 6.0f);
		break;
	case EMeridianDiveEvent::OxygenOut:
		Recover(Water, NSLOCTEXT("Meridian", "AirOut", "The reserve runs dry. The dock crew reels you in on the tether; you come to on the dock."));
		break;
	case EMeridianDiveEvent::PressureWarning:
		DiveMessage(this, FText::Format(NSLOCTEXT("Meridian", "PressureWarn", "Pressure warning: the suit is rated to {0} m. Turn back."),
			FText::AsNumber(FMath::RoundToInt(Params.SafeDepthMetres))), EMeridianFeedbackKind::Refusal, 5.0f);
		break;
	case EMeridianDiveEvent::PressureAscent:
		Recover(Water, NSLOCTEXT("Meridian", "PressureAscent", "The suit forces an emergency ascent. The canyon needs the submersible."));
		break;
	case EMeridianDiveEvent::None:
		break;
	}
}
