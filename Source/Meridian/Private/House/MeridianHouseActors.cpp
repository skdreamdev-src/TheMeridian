#include "House/MeridianHouseActors.h"
#include "Ability/MeridianAbilityEvents.h"
#include "Audio/MeridianAudioSubsystem.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Game/MeridianDialogueSubsystem.h"
#include "Game/MeridianFeedbackSubsystem.h"
#include "Meridian.h"
#include "Quest/MeridianQuestSubsystem.h"
#include "UObject/ConstructorHelpers.h"

// -------------------------------------------------------------------------------------------------
// Hidden passage

AMeridianHiddenPassage::AMeridianHiddenPassage()
{
	Prompt.ActionText = NSLOCTEXT("Meridian", "StepThrough", "Step through");
	Prompt.TargetName = NSLOCTEXT("Meridian", "HiddenDoorway", "Hidden doorway");
}

void AMeridianHiddenPassage::BeginPlay()
{
	Super::BeginPlay();
	if (UMeridianAbilityEventSubsystem* Events = GetWorld()->GetSubsystem<UMeridianAbilityEventSubsystem>())
	{
		AbilityHandle = Events->OnAbilityUsed.AddUObject(this, &AMeridianHiddenPassage::HandleWorldAbility);
	}
	// Restore the state progress already earned (after a load or a return visit).
	if (StartOpenConditions.Num() > 0 && MeridianActions::ConditionsPass(StartOpenConditions, this))
	{
		Reveal(false);
		Open();
	}
	else if (StartRevealedConditions.Num() > 0 && MeridianActions::ConditionsPass(StartRevealedConditions, this))
	{
		Reveal(false);
	}
}

void AMeridianHiddenPassage::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UMeridianAbilityEventSubsystem* Events = GetWorld()->GetSubsystem<UMeridianAbilityEventSubsystem>())
	{
		Events->OnAbilityUsed.Remove(AbilityHandle);
	}
	Super::EndPlay(Reason);
}

void AMeridianHiddenPassage::HandleWorldAbility(FGameplayTag AbilityId, AActor* User, AActor* Target)
{
	if (bRevealed || AbilityId != RevealAbility || !User || FVector::Dist(User->GetActorLocation(), GetActorLocation()) > RevealRadius)
	{
		return;
	}
	if (RevealConditions.Num() > 0 && !MeridianActions::ConditionsPass(RevealConditions, this))
	{
		if (!RevealHint.IsEmpty())
		{
			if (UMeridianFeedbackSubsystem* Feedback = GetGameInstance() ? GetGameInstance()->GetSubsystem<UMeridianFeedbackSubsystem>() : nullptr)
			{
				Feedback->PushMessage(RevealHint, EMeridianFeedbackKind::Info);
			}
		}
		return;
	}
	Reveal(true);
}

void AMeridianHiddenPassage::Reveal(bool bRunActions)
{
	bRevealed = true;
	// Graybox stand-in for the ghosted outline: the wall thins to a frame the player can read as a doorway.
	FVector Scale = GetActorScale3D();
	Scale.X = FMath::Min(Scale.X, 0.1f);
	SetActorScale3D(Scale);
	UE_LOG(LogMeridian, Log, TEXT("House: %s revealed"), *GetName());
	if (bRunActions)
	{
		MeridianActions::ExecuteAll(RevealActions, {}, FText::GetEmpty(), this);
	}
}

bool AMeridianHiddenPassage::CanInteract_Implementation(AActor* Interactor) const
{
	return bRevealed && !bOpen && Super::CanInteract_Implementation(Interactor);
}

FMeridianResult AMeridianHiddenPassage::Interact_Implementation(AActor* Interactor)
{
	if (!CanInteract_Implementation(Interactor))
	{
		return FMeridianResult::Fail(EMeridianReason::InteractionRejected, GetName());
	}
	Open();
	return MeridianActions::ExecuteAll(Actions, Conditions, ConditionFailedMessage, this);
}

void AMeridianHiddenPassage::Open()
{
	bOpen = true;
	Mesh->SetVisibility(false);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

// -------------------------------------------------------------------------------------------------
// Room state

AMeridianRoomStateActor::AMeridianRoomStateActor()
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

void AMeridianRoomStateActor::BeginPlay()
{
	Super::BeginPlay();
	if (UMeridianQuestSubsystem* Quests = GetGameInstance() ? GetGameInstance()->GetSubsystem<UMeridianQuestSubsystem>() : nullptr)
	{
		Quests->OnQuestStateChanged.AddUniqueDynamic(this, &AMeridianRoomStateActor::HandleQuestChanged);
		Quests->OnObjectiveCompleted.AddUniqueDynamic(this, &AMeridianRoomStateActor::HandleObjectiveCompleted);
	}
	if (UMeridianDialogueSubsystem* Dialogue = GetGameInstance() ? GetGameInstance()->GetSubsystem<UMeridianDialogueSubsystem>() : nullptr)
	{
		Dialogue->OnDialogueEnded.AddUniqueDynamic(this, &AMeridianRoomStateActor::HandleDialogueEnded);
	}
	Refresh(false);
}

void AMeridianRoomStateActor::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UMeridianQuestSubsystem* Quests = GetGameInstance() ? GetGameInstance()->GetSubsystem<UMeridianQuestSubsystem>() : nullptr)
	{
		Quests->OnQuestStateChanged.RemoveDynamic(this, &AMeridianRoomStateActor::HandleQuestChanged);
		Quests->OnObjectiveCompleted.RemoveDynamic(this, &AMeridianRoomStateActor::HandleObjectiveCompleted);
	}
	if (UMeridianDialogueSubsystem* Dialogue = GetGameInstance() ? GetGameInstance()->GetSubsystem<UMeridianDialogueSubsystem>() : nullptr)
	{
		Dialogue->OnDialogueEnded.RemoveDynamic(this, &AMeridianRoomStateActor::HandleDialogueEnded);
	}
	Super::EndPlay(Reason);
}

void AMeridianRoomStateActor::HandleQuestChanged(FName QuestId, EMeridianQuestState NewState)
{
	Refresh(true);
}

void AMeridianRoomStateActor::HandleObjectiveCompleted(FName QuestId, FName ObjectiveId)
{
	Refresh(true);
}

void AMeridianRoomStateActor::HandleDialogueEnded(FName DialogueId)
{
	Refresh(true);
}

void AMeridianRoomStateActor::Refresh(bool bAnnounce)
{
	const bool bNow = ChangedWhen.Num() > 0 && MeridianActions::ConditionsPass(ChangedWhen, this);
	if (bNow == bChanged && HasActorBegunPlay() && bAnnounce)
	{
		return;
	}
	const bool bWasChanged = bChanged;
	bChanged = bNow;
	ApplyPresence();
	if (bAnnounce && bWasChanged != bChanged)
	{
		UE_LOG(LogMeridian, Log, TEXT("House: room state %s %s"), *GetName(), bChanged ? TEXT("changed") : TEXT("restored"));
		UGameInstance* GameInstance = GetGameInstance();
		if (UMeridianAudioSubsystem* Audio = GameInstance ? GameInstance->GetSubsystem<UMeridianAudioSubsystem>() : nullptr)
		{
			Audio->PlayOneShot(ChangeSound, EMeridianAudioBus::Sfx);
		}
		if (!ChangeMessage.IsEmpty())
		{
			if (UMeridianFeedbackSubsystem* Feedback = GameInstance ? GameInstance->GetSubsystem<UMeridianFeedbackSubsystem>() : nullptr)
			{
				Feedback->PushMessage(ChangeMessage, EMeridianFeedbackKind::Info);
			}
		}
	}
}

void AMeridianRoomStateActor::ApplyPresence()
{
	const bool bPresent = bRemovedByChange ? !bChanged : bChanged;
	Mesh->SetVisibility(bPresent);
	Mesh->SetCollisionEnabled(bPresent ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
}
