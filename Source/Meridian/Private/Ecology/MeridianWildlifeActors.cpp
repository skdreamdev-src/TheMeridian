#include "Ecology/MeridianWildlifeActors.h"
#include "Ability/MeridianAbilityEvents.h"
#include "Audio/MeridianAudioSubsystem.h"
#include "Components/StaticMeshComponent.h"
#include "Core/MeridianGameplayTags.h"
#include "Core/MeridianProfileAccess.h"
#include "Dive/MeridianDiveActors.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Game/MeridianFeedbackSubsystem.h"
#include "GameFramework/PlayerController.h"
#include "Meridian.h"
#include "Quest/MeridianQuestSubsystem.h"
#include "Save/MeridianSaveTypes.h"
#include "Stealth/MeridianNetworkActors.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	void FieldMessage(const UObject* WorldContext, const FText& Message, EMeridianFeedbackKind Kind = EMeridianFeedbackKind::Info)
	{
		const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
		const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
		if (UMeridianFeedbackSubsystem* Feedback = GameInstance ? GameInstance->GetSubsystem<UMeridianFeedbackSubsystem>() : nullptr)
		{
			Feedback->PushMessage(Message, Kind);
		}
	}

	APawn* PlayerPawn(const UWorld* World)
	{
		const APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
		return Player ? Player->GetPawn() : nullptr;
	}
}

namespace MeridianField
{
	bool RecordSign(const UObject* WorldContext, FName SpeciesId, const FText& SpeciesName, EMeridianSignKind Kind)
	{
		FMeridianSaveData* Profile = MeridianProfile::GetActive(WorldContext);
		if (!Profile)
		{
			return false;
		}
		const FName Evidence = MeridianEcology::SignEvidenceId(SpeciesId, Kind, MeridianEcology::WorldSegment(Profile->Player.CurrentWorldId));
		const bool bNew = !Profile->Journal.EvidenceIds.Contains(Evidence);
		if (bNew)
		{
			Profile->Journal.EvidenceIds.Add(Evidence);
		}
		TSet<EMeridianSignKind> Signs;
		MeridianEcology::ConfidenceFromJournal(Profile->Journal.EvidenceIds, SpeciesId, &Signs);
		FieldMessage(WorldContext, MeridianEcology::Describe(SpeciesName, Signs), bNew ? EMeridianFeedbackKind::Positive : EMeridianFeedbackKind::Info);
		UE_LOG(LogMeridian, Log, TEXT("Field: %s %s (%s)"), *SpeciesId.ToString(), *Evidence.ToString(), bNew ? TEXT("new") : TEXT("already noted"));
		return bNew;
	}
}

// -------------------------------------------------------------------------------------------------
// Wildlife

AMeridianWildlife::AMeridianWildlife()
{
	PrimaryActorTick.bCanEverTick = true;
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	SetRootComponent(Body);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Shape(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (Shape.Succeeded())
	{
		Body->SetStaticMesh(Shape.Object);
	}
	Body->SetCollisionProfileName(TEXT("BlockAllDynamic"));
}

void AMeridianWildlife::BeginPlay()
{
	Super::BeginPlay();
	if (UMeridianAbilityEventSubsystem* Events = GetWorld()->GetSubsystem<UMeridianAbilityEventSubsystem>())
	{
		AbilityHandle = Events->OnAbilityUsed.AddUObject(this, &AMeridianWildlife::HandleWorldAbility);
	}
	if (UMeridianQuestSubsystem* Quests = GetGameInstance() ? GetGameInstance()->GetSubsystem<UMeridianQuestSubsystem>() : nullptr)
	{
		Quests->OnObjectiveCompleted.AddUniqueDynamic(this, &AMeridianWildlife::HandleQuestEvent);
	}
	RefreshRoute();
	NextCall = GetWorld()->GetTimeSeconds() + FMath::FRandRange(3.0f, 8.0f);
}

void AMeridianWildlife::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UMeridianAbilityEventSubsystem* Events = GetWorld()->GetSubsystem<UMeridianAbilityEventSubsystem>())
	{
		Events->OnAbilityUsed.Remove(AbilityHandle);
	}
	if (UMeridianQuestSubsystem* Quests = GetGameInstance() ? GetGameInstance()->GetSubsystem<UMeridianQuestSubsystem>() : nullptr)
	{
		Quests->OnObjectiveCompleted.RemoveDynamic(this, &AMeridianWildlife::HandleQuestEvent);
	}
	Super::EndPlay(Reason);
}

void AMeridianWildlife::HandleQuestEvent(FName QuestId, FName ObjectiveId)
{
	RefreshRoute();
}

void AMeridianWildlife::RefreshRoute()
{
	const bool bNow = AlternatePatrolPoints.Num() > 0 && AlternateWhen.Num() > 0 && MeridianActions::ConditionsPass(AlternateWhen, this);
	if (bNow != bAlternate)
	{
		bAlternate = bNow;
		PatrolIndex = 0;
		PatrolDirection = 1;
		UE_LOG(LogMeridian, Log, TEXT("Wildlife: %s takes its %s route"), *GetName(), bAlternate ? TEXT("alternate") : TEXT("usual"));
	}
}

void AMeridianWildlife::MoveToward(const FVector& Goal, float MoveSpeed, float DeltaSeconds)
{
	const FVector ToGoal = Goal - GetActorLocation();
	const float Step = MoveSpeed * DeltaSeconds;
	if (ToGoal.Size() <= Step)
	{
		SetActorLocation(Goal);
		return;
	}
	SetActorLocation(GetActorLocation() + ToGoal.GetSafeNormal() * Step);
	SetActorRotation(FRotator(0.0f, ToGoal.Rotation().Yaw, 0.0f));
}

void AMeridianWildlife::Patrol(float DeltaSeconds)
{
	const TArray<FVector>& Route = bAlternate ? AlternatePatrolPoints : PatrolPoints;
	if (Route.Num() == 0)
	{
		return;
	}
	PatrolIndex = FMath::Clamp(PatrolIndex, 0, Route.Num() - 1);
	const FVector Goal = Route[PatrolIndex];
	MoveToward(Goal, Speed, DeltaSeconds);
	if (FVector::Dist(GetActorLocation(), Goal) < 1.0f)
	{
		if (bAlternate && PatrolIndex == Route.Num() - 1 && !bAlternateArrived)
		{
			bAlternateArrived = true;
			UE_LOG(LogMeridian, Log, TEXT("Wildlife: %s reached the end of its alternate route"), *GetName());
			MeridianActions::ExecuteAll(AlternateArrivalActions, {}, FText::GetEmpty(), this);
		}
		if (Route.Num() > 1)
		{
			if (PatrolIndex + PatrolDirection < 0 || PatrolIndex + PatrolDirection >= Route.Num())
			{
				PatrolDirection = -PatrolDirection;
			}
			PatrolIndex += PatrolDirection;
		}
	}
}

void AMeridianWildlife::BluffCharge(AActor* Player, float DeltaSeconds)
{
	if (bCharged || !Player)
	{
		return; // one charge per reaction; then it holds its ground
	}
	MoveToward(Player->GetActorLocation() * FVector(1, 1, 0) + FVector(0, 0, GetActorLocation().Z), Speed * 4.0f, DeltaSeconds);
	if (FVector::Dist2D(GetActorLocation(), Player->GetActorLocation()) < 250.0f)
	{
		bCharged = true;
		const FVector Away = (Player->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
		const FVector Safe = GetActorLocation() + Away * (Params.ComfortRadius + 200.0f);
		MeridianNetwork::RecoverPlayer(this, FVector(Safe.X, Safe.Y, Player->GetActorLocation().Z + 20.0f), (GetActorLocation() - Safe).Rotation().Yaw);
	}
}

void AMeridianWildlife::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	APawn* Player = PlayerPawn(GetWorld());
	const float Distance = Player ? FVector::Dist2D(Player->GetActorLocation(), GetActorLocation()) : TNumericLimits<float>::Max();
	const EMeridianWildlifeState Before = Awareness.State;
	const EMeridianWildlifeState Now = MeridianEcology::UpdateAwareness(Awareness, Distance, DeltaSeconds, Params);
	if (Now != Before)
	{
		if (Now == EMeridianWildlifeState::Wary && !WaryMessage.IsEmpty())
		{
			FieldMessage(this, WaryMessage);
		}
		else if (Now == EMeridianWildlifeState::Reacting && !ReactMessage.IsEmpty())
		{
			FieldMessage(this, ReactMessage);
		}
		if (Now != EMeridianWildlifeState::Reacting)
		{
			bCharged = false;
		}
	}

	switch (Now)
	{
	case EMeridianWildlifeState::Calm:
		Patrol(DeltaSeconds);
		break;
	case EMeridianWildlifeState::Wary:
		if (Player)
		{
			SetActorRotation(FRotator(0.0f, (Player->GetActorLocation() - GetActorLocation()).Rotation().Yaw, 0.0f)); // watches the player
		}
		break;
	case EMeridianWildlifeState::Reacting:
		if (Params.Temperament == EMeridianTemperament::Skittish)
		{
			if (!RetreatPoint.IsNearlyZero())
			{
				MoveToward(RetreatPoint, Speed * 3.0f, DeltaSeconds);
			}
		}
		else
		{
			BluffCharge(Player, DeltaSeconds);
		}
		break;
	}

	const double Time = GetWorld()->GetTimeSeconds();
	if (bCalls && Time >= NextCall)
	{
		NextCall = Time + FMath::FRandRange(8.0f, 14.0f);
		if (UMeridianAudioSubsystem* Audio = GetGameInstance() ? GetGameInstance()->GetSubsystem<UMeridianAudioSubsystem>() : nullptr)
		{
			Audio->PlayOneShot(CallSound, EMeridianAudioBus::Creature);
		}
	}
}

bool AMeridianWildlife::PlayerCanSee(const AActor* Player) const
{
	const FVector Eye = Player->GetActorLocation() + FVector(0, 0, 60);
	const FVector ToAnimal = GetActorLocation() - Eye;
	const APawn* Pawn = Cast<APawn>(Player);
	const FVector Facing = Pawn && Pawn->GetController() ? Pawn->GetController()->GetControlRotation().Vector() : Player->GetActorForwardVector();
	if (FVector::DotProduct(ToAnimal.GetSafeNormal(), Facing.GetSafeNormal()) < FMath::Cos(FMath::DegreesToRadians(30.0f)))
	{
		return false; // not in front of the player's binoculars
	}
	FCollisionQueryParams Query(SCENE_QUERY_STAT(MeridianWildlifeSight), false, Player);
	FHitResult Hit;
	return !GetWorld()->LineTraceSingleByChannel(Hit, Eye, GetActorLocation(), ECC_Visibility, Query) || Hit.GetActor() == this;
}

void AMeridianWildlife::HandleWorldAbility(FGameplayTag AbilityId, AActor* User, AActor* Target)
{
	if (AbilityId == MeridianTags::Ability_EchoPulse)
	{
		float Distance = 0.0f;
		if (MeridianSonar::PulseReaches(User, this, Distance))
		{
			FieldMessage(this, MeridianSonar::DescribeReturn(EMeridianSonarKind::Creature, SpeciesName, Distance));
			if (!bSonarReturned)
			{
				bSonarReturned = true;
				MeridianActions::ExecuteAll(SonarActions, {}, FText::GetEmpty(), this);
			}
		}
		return;
	}
	if (!MeridianEcology::IsObservationAbility(AbilityId) || !User)
	{
		return;
	}
	const float Distance = FVector::Dist2D(User->GetActorLocation(), GetActorLocation());
	if (Distance <= ObserveRange && PlayerCanSee(User))
	{
		if (Distance < Params.ComfortRadius)
		{
			FieldMessage(this, FText::Format(NSLOCTEXT("Meridian", "TooClose", "Too close to note the {0} calmly. Watch from further away."), SpeciesName));
			return;
		}
		MeridianField::RecordSign(this, SpeciesId, SpeciesName, EMeridianSignKind::Sighting);
		if (!bSighted)
		{
			bSighted = true;
			MeridianActions::ExecuteAll(SightingActions, {}, FText::GetEmpty(), this);
		}
	}
	else if (bCalls && Distance <= CallHearingRange)
	{
		MeridianField::RecordSign(this, SpeciesId, SpeciesName, EMeridianSignKind::Call);
	}
}

// -------------------------------------------------------------------------------------------------
// Field sign

AMeridianFieldSign::AMeridianFieldSign()
{
	Prompt.ActionText = NSLOCTEXT("Meridian", "ReadSign", "Read");
	Prompt.TargetName = NSLOCTEXT("Meridian", "Tracks", "Tracks");
}

FMeridianResult AMeridianFieldSign::Interact_Implementation(AActor* Interactor)
{
	if (!CanInteract_Implementation(Interactor))
	{
		return FMeridianResult::Fail(EMeridianReason::InteractionRejected, GetName());
	}
	MeridianField::RecordSign(this, SpeciesId, SpeciesName, Kind);
	return MeridianActions::ExecuteAll(Actions, Conditions, ConditionFailedMessage, this);
}

// -------------------------------------------------------------------------------------------------
// Camera trap

AMeridianCameraTrap::AMeridianCameraTrap()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.2f;
	Prompt.ActionText = NSLOCTEXT("Meridian", "PlaceTrap", "Place");
	Prompt.TargetName = NSLOCTEXT("Meridian", "CameraTrap", "Camera trap post");
}

bool AMeridianCameraTrap::CanInteract_Implementation(AActor* Interactor) const
{
	return !bPlaced && Super::CanInteract_Implementation(Interactor);
}

FMeridianResult AMeridianCameraTrap::Interact_Implementation(AActor* Interactor)
{
	if (!CanInteract_Implementation(Interactor))
	{
		return FMeridianResult::Fail(EMeridianReason::InteractionRejected, GetName());
	}
	const FMeridianResult Result = MeridianActions::ExecuteAll(Actions, Conditions, ConditionFailedMessage, this);
	if (Result.IsOk())
	{
		bPlaced = true;
		FieldMessage(this, NSLOCTEXT("Meridian", "TrapPlaced", "Camera trap set. Leave the area so the animals come back."));
	}
	return Result;
}

void AMeridianCameraTrap::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bPlaced)
	{
		return;
	}
	for (TActorIterator<AMeridianWildlife> It(GetWorld()); It; ++It)
	{
		if (!Photographed.Contains(It->SpeciesId) && FVector::Dist2D(It->GetActorLocation(), GetActorLocation()) <= TriggerRadius)
		{
			Photographed.Add(It->SpeciesId);
			MeridianField::RecordSign(this, It->SpeciesId, It->SpeciesName, EMeridianSignKind::CameraTrap);
			MeridianActions::ExecuteAll(PhotoActions, {}, FText::GetEmpty(), this);
		}
	}
}
