#include "Stealth/MeridianSecurityDetector.h"
#include "Ability/MeridianAbilityEvents.h"
#include "Audio/MeridianAudioSubsystem.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Game/MeridianCharacter.h"
#include "Game/MeridianFeedbackSubsystem.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Core/MeridianProfileAccess.h"
#include "Meridian.h"
#include "Save/MeridianSaveTypes.h"
#include "Stealth/MeridianNetworkActors.h"
#include "Stealth/MeridianStealthSubsystem.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

AMeridianSecurityDetector::AMeridianSecurityDetector()
{
	PrimaryActorTick.bCanEverTick = true;
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	SetRootComponent(Body);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cone(TEXT("/Engine/BasicShapes/Cone.Cone"));
	if (Cone.Succeeded())
	{
		Body->SetStaticMesh(Cone.Object);
	}
	Body->SetRelativeScale3D(FVector(0.6f, 0.6f, 0.8f));
	Body->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	DisplayName = NSLOCTEXT("Meridian", "SecurityCamera", "Security camera");
}

void AMeridianSecurityDetector::BeginPlay()
{
	Super::BeginPlay();
	BaseYaw = GetActorRotation().Yaw;
	bWarnOnSuspicious = bAlwaysWarnWhenSuspicious;
	const FMeridianSaveData* Profile = MeridianProfile::GetActive(this);
	if (bRespectsReducedIntensity && Profile && Profile->Settings.Accessibility.bHouseReducedIntensity)
	{
		bReducedIntensity = true;
		bWarnOnSuspicious = true;
		Params.SecondsToAlert *= 2.0f;
		PatrolSpeed *= 0.6f;
	}
	if (UMeridianStealthSubsystem* Stealth = GetWorld()->GetSubsystem<UMeridianStealthSubsystem>())
	{
		Stealth->RegisterDetector(this);
	}
	if (HearingRadiusCm > 0.0f)
	{
		if (UMeridianAbilityEventSubsystem* Events = GetWorld()->GetSubsystem<UMeridianAbilityEventSubsystem>())
		{
			AbilityHandle = Events->OnAbilityUsed.AddUObject(this, &AMeridianSecurityDetector::HandleWorldAbility);
		}
	}
	SetDormantVisuals(IsDormant());
}

void AMeridianSecurityDetector::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UMeridianStealthSubsystem* Stealth = GetWorld()->GetSubsystem<UMeridianStealthSubsystem>())
	{
		Stealth->UnregisterDetector(this);
	}
	if (UMeridianAbilityEventSubsystem* Events = GetWorld()->GetSubsystem<UMeridianAbilityEventSubsystem>())
	{
		Events->OnAbilityUsed.Remove(AbilityHandle);
	}
	Super::EndPlay(Reason);
}

bool AMeridianSecurityDetector::IsDormant() const
{
	return ActiveWhen.Num() > 0 && !MeridianActions::ConditionsPass(ActiveWhen, this);
}

void AMeridianSecurityDetector::SetDormantVisuals(bool bDormant)
{
	if (bShownDormant != bDormant)
	{
		bShownDormant = bDormant;
		SetActorHiddenInGame(bDormant);
		SetActorEnableCollision(!bDormant);
	}
}

void AMeridianSecurityDetector::HandleWorldAbility(FGameplayTag AbilityId, AActor* User, AActor* Target)
{
	if (HearingRadiusCm <= 0.0f || !User || !HeardAbilities.HasTagExact(AbilityId) || bRecoveryPending || IsDormant()
		|| FVector::Dist(User->GetActorLocation(), GetActorLocation()) > HearingRadiusCm)
	{
		return;
	}
	Distract(User->GetActorLocation(), HeardSeconds);
	UE_LOG(LogMeridian, Log, TEXT("Stealth: %s heard %s"), *GetName(), *AbilityId.ToString());
	if (UMeridianFeedbackSubsystem* Feedback = !HeardMessage.IsEmpty() && GetGameInstance() ? GetGameInstance()->GetSubsystem<UMeridianFeedbackSubsystem>() : nullptr)
	{
		Feedback->PushMessage(HeardMessage, EMeridianFeedbackKind::Info, 4.0f);
	}
}

void AMeridianSecurityDetector::Blind(float Seconds)
{
	BlindUntil = FMath::Max(BlindUntil, GetWorld()->GetTimeSeconds() + FMath::Max(Seconds, 0.0f));
}

void AMeridianSecurityDetector::Distract(const FVector& Point, float Seconds)
{
	DistractPoint = Point;
	DistractUntil = FMath::Max(DistractUntil, GetWorld()->GetTimeSeconds() + FMath::Max(Seconds, 0.0f));
}

bool AMeridianSecurityDetector::IsBlind() const
{
	return GetWorld() && GetWorld()->GetTimeSeconds() < BlindUntil;
}

bool AMeridianSecurityDetector::IsDistracted() const
{
	return GetWorld() && GetWorld()->GetTimeSeconds() < DistractUntil;
}

FVector AMeridianSecurityDetector::GetSensorLocation() const
{
	return GetActorLocation();
}

FVector AMeridianSecurityDetector::GetSensorForward() const
{
	if (IsDistracted())
	{
		return (DistractPoint - GetSensorLocation()).GetSafeNormal();
	}
	return FRotator(SensorPitchDegrees, GetActorRotation().Yaw, 0.0f).Vector();
}

bool AMeridianSecurityDetector::CanSee(const AActor* Target) const
{
	if (!Target)
	{
		return false;
	}
	const FVector Eye = GetSensorLocation();
	const FVector TargetLocation = Target->GetActorLocation();
	if (!MeridianStealth::IsInViewCone(Eye, GetSensorForward(), TargetLocation, Params))
	{
		return false;
	}
	FCollisionQueryParams Query(SCENE_QUERY_STAT(MeridianDetectorSight), false, this);
	FHitResult Hit;
	const bool bBlocked = GetWorld()->LineTraceSingleByChannel(Hit, Eye, TargetLocation, ECC_Visibility, Query);
	return !bBlocked || Hit.GetActor() == Target;
}

void AMeridianSecurityDetector::UpdatePose(float DeltaSeconds)
{
	if (bApproachesDistraction && IsDistracted())
	{
		// A creature drawn to a light or a sound: it swims level toward the point and stops short of it.
		const FVector Location = GetActorLocation();
		FVector ToPoint = DistractPoint - Location;
		ToPoint.Z = 0.0f;
		const float Remaining = ToPoint.Size() - ApproachStopCm;
		if (Remaining > 1.0f)
		{
			SetActorLocation(Location + ToPoint.GetSafeNormal() * FMath::Min(PatrolSpeed * DeltaSeconds, Remaining));
		}
		if (!ToPoint.IsNearlyZero())
		{
			SetActorRotation(FRotator(0.0f, ToPoint.Rotation().Yaw, 0.0f));
		}
		return;
	}
	if (PatrolPoints.Num() >= 2)
	{
		PatrolTarget = FMath::Clamp(PatrolTarget, 0, PatrolPoints.Num() - 1);
		const FVector Location = GetActorLocation();
		const FVector Goal = PatrolPoints[PatrolTarget];
		const FVector ToGoal = Goal - Location;
		const float Step = PatrolSpeed * DeltaSeconds;
		if (ToGoal.Size() <= Step)
		{
			SetActorLocation(Goal);
			if (PatrolTarget + PatrolDirection < 0 || PatrolTarget + PatrolDirection >= PatrolPoints.Num())
			{
				PatrolDirection = -PatrolDirection; // ping-pong
			}
			PatrolTarget += PatrolDirection;
		}
		else
		{
			SetActorLocation(Location + ToGoal.GetSafeNormal() * Step);
			SetActorRotation(FRotator(0.0f, ToGoal.Rotation().Yaw, 0.0f));
		}
	}
	else if (SweepDegrees > 0.0f)
	{
		const float Phase = 2.0f * UE_PI * static_cast<float>(GetWorld()->GetTimeSeconds()) / SweepPeriodSeconds;
		SetActorRotation(FRotator(0.0f, BaseYaw + SweepDegrees * FMath::Sin(Phase), 0.0f));
	}
}

void AMeridianSecurityDetector::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const bool bDormant = IsDormant();
	SetDormantVisuals(bDormant);
	if (bDormant)
	{
		DetectorState = FMeridianDetectorState(); // wakes unaware
		return;
	}
	UpdatePose(DeltaSeconds);

	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	const APawn* Pawn = Player ? Player->GetPawn() : nullptr;
	const AMeridianCharacter* Character = Cast<AMeridianCharacter>(Pawn);
	const bool bInVehicle = Character && Character->IsInVehicle(); // a hull, not a swimmer: creatures and cameras ignore it
	const bool bSeen = Pawn && !bInVehicle && !IsBlind() && !bRecoveryPending && CanSee(Pawn);
	const float Distance = Pawn ? FVector::Dist(GetSensorLocation(), Pawn->GetActorLocation()) : Params.RangeCm;

	const EMeridianAlertState Before = DetectorState.State;
	MeridianStealth::Update(DetectorState, bSeen, Distance, DeltaSeconds, Params);
	if (Before != EMeridianAlertState::Alerted && DetectorState.State == EMeridianAlertState::Alerted)
	{
		HandleAlerted();
	}
	else if (bWarnOnSuspicious && Before == EMeridianAlertState::Unaware && DetectorState.State == EMeridianAlertState::Suspicious && !SuspiciousWarning.IsEmpty())
	{
		if (UMeridianFeedbackSubsystem* Feedback = GetGameInstance() ? GetGameInstance()->GetSubsystem<UMeridianFeedbackSubsystem>() : nullptr)
		{
			Feedback->PushMessage(SuspiciousWarning, EMeridianFeedbackKind::Info, 3.0f);
		}
	}

	// Audible movement: footsteps while patrolling.
	const double Now = GetWorld()->GetTimeSeconds();
	if (PatrolPoints.Num() >= 2 && !MovementCueSound.IsNull() && Now >= NextMovementCue)
	{
		NextMovementCue = Now + MovementCueInterval;
		if (UMeridianAudioSubsystem* Audio = GetGameInstance() ? GetGameInstance()->GetSubsystem<UMeridianAudioSubsystem>() : nullptr)
		{
			Audio->PlayOneShot(MovementCueSound, EMeridianAudioBus::Creature);
		}
	}
}

void AMeridianSecurityDetector::HandleAlerted()
{
	++AlertCount;
	UE_LOG(LogMeridian, Log, TEXT("Stealth: %s alerted (%d)"), *GetName(), AlertCount);
	UGameInstance* GameInstance = GetGameInstance();
	if (UMeridianAudioSubsystem* Audio = GameInstance ? GameInstance->GetSubsystem<UMeridianAudioSubsystem>() : nullptr)
	{
		Audio->PlayOneShot(AlertSound, EMeridianAudioBus::Sfx);
	}
	if (UMeridianFeedbackSubsystem* Feedback = GameInstance ? GameInstance->GetSubsystem<UMeridianFeedbackSubsystem>() : nullptr)
	{
		Feedback->PushMessage(!AlertMessage.IsEmpty() ? AlertMessage
			: FText::Format(NSLOCTEXT("Meridian", "Detected", "Detected by the {0}. Security returns you to the last safe point."), DisplayName),
			EMeridianFeedbackKind::Info, 5.0f);
	}
	MeridianActions::ExecuteAll(OnAlertActions, {}, FText::GetEmpty(), this);

	if (!RecoveryLocation.IsNearlyZero())
	{
		// A short beat so the alert reads before the player is moved.
		bRecoveryPending = true;
		TWeakObjectPtr<AMeridianSecurityDetector> WeakThis(this);
		FTimerHandle Handle;
		GetWorldTimerManager().SetTimer(Handle, [WeakThis]()
		{
			if (WeakThis.IsValid())
			{
				MeridianNetwork::RecoverPlayer(WeakThis.Get(), WeakThis->RecoveryLocation, WeakThis->RecoveryYaw);
				WeakThis->bRecoveryPending = false;
			}
		}, 1.0f, false);
	}
}
