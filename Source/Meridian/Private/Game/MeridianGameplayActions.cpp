#include "Game/MeridianGameplayActions.h"
#include "Ability/MeridianAbilityComponent.h"
#include "Audio/MeridianAudioSubsystem.h"
#include "Core/MeridianGameplayTags.h"
#include "Game/MeridianEpilogue.h"
#include "UI/MeridianMenuSubsystem.h"
#include "Core/MeridianIds.h"
#include "Core/MeridianProfileAccess.h"
#include "Game/MeridianDialogueSubsystem.h"
#include "Game/MeridianFeedbackSubsystem.h"
#include "Meridian.h"
#include "Quest/MeridianQuestDefinition.h"
#include "Quest/MeridianQuestSubsystem.h"
#include "Save/MeridianSaveSubsystem.h"
#include "Stealth/MeridianNetworkActors.h"
#include "Stealth/MeridianSecurityDetector.h"
#include "EngineUtils.h"
#include "Train/MeridianTrainTypes.h"
#include "Game/MeridianCharacter.h"
#include "Vehicle/MeridianVehicle.h"
#include "World/MeridianTravelSubsystem.h"
#include "World/MeridianWorldDefinition.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

namespace
{
	UGameInstance* ActionGameInstance(const UObject* WorldContext)
	{
		const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
		return World ? World->GetGameInstance() : nullptr;
	}

	void ActionFeedback(const UObject* WorldContext, const FText& Message, EMeridianFeedbackKind Kind = EMeridianFeedbackKind::Info)
	{
		if (UGameInstance* GameInstance = ActionGameInstance(WorldContext))
		{
			if (UMeridianFeedbackSubsystem* Feedback = GameInstance->GetSubsystem<UMeridianFeedbackSubsystem>())
			{
				Feedback->PushMessage(Message, Kind);
			}
		}
	}

	/** Player-facing sentence for a refused action (UI never shows developer Detail). */
	FText ActionRefusalText(EMeridianReason Reason)
	{
		switch (Reason)
		{
		case EMeridianReason::ObjectiveNotInCurrentStage:
		case EMeridianReason::QuestNotActive:
		case EMeridianReason::QuestPrerequisitesNotMet:
			return NSLOCTEXT("Meridian", "NotYet", "Not yet. Something else needs doing first.");
		case EMeridianReason::SaveBlockedDuringTravel:
			return NSLOCTEXT("Meridian", "NoSaveTravel", "Cannot save while the gate is active.");
		case EMeridianReason::TravelAlreadyInProgress:
			return NSLOCTEXT("Meridian", "Travelling", "The gate is already opening.");
		case EMeridianReason::MapUnavailable:
			return NSLOCTEXT("Meridian", "GateNoDestination", "The gate flickers, but nothing answers on the other side yet.");
		default:
			return NSLOCTEXT("Meridian", "Nothing", "Nothing happens.");
		}
	}
}

namespace MeridianActions
{
	bool ConditionsPass(const TArray<FMeridianDialogueCondition>& Conditions, const UObject* WorldContext)
	{
		const FMeridianSaveData* Profile = MeridianProfile::GetActive(WorldContext);
		if (!Profile)
		{
			return Conditions.Num() == 0;
		}
		for (const FMeridianDialogueCondition& Condition : Conditions)
		{
			if (!MeridianDialogue::EvaluateCondition(Condition, *Profile, FMeridianWorldStateRegistry::Project()))
			{
				return false;
			}
		}
		return true;
	}

	FMeridianResult Execute(const FMeridianGameplayAction& Action, const UObject* WorldContext)
	{
		UGameInstance* GameInstance = ActionGameInstance(WorldContext);
		if (!GameInstance)
		{
			return FMeridianResult::Fail(EMeridianReason::InvalidArgument, TEXT("no game instance"));
		}

		switch (Action.Type)
		{
		case EMeridianActionType::StartQuest:
		{
			UMeridianQuestSubsystem* Quests = GameInstance->GetSubsystem<UMeridianQuestSubsystem>();
			if (!Action.Quest)
			{
				return FMeridianResult::Fail(EMeridianReason::InvalidArgument, TEXT("StartQuest without quest"));
			}
			const EMeridianQuestState State = Quests->GetQuestState(Action.Quest->QuestId);
			if (State == EMeridianQuestState::Active || State == EMeridianQuestState::Completed)
			{
				return FMeridianResult::Ok(); // already running or done: starting again is a no-op, not an error
			}
			const FMeridianResult Result = Quests->StartQuest(Action.Quest);
			if (Result.IsOk())
			{
				ActionFeedback(WorldContext, FText::Format(NSLOCTEXT("Meridian", "QuestStarted", "New objective: {0}"), Action.Quest->Title),
					EMeridianFeedbackKind::Positive);
			}
			return Result;
		}
		case EMeridianActionType::CompleteObjective:
		{
			if (!Action.Quest)
			{
				return FMeridianResult::Fail(EMeridianReason::InvalidArgument, TEXT("CompleteObjective without quest"));
			}
			return GameInstance->GetSubsystem<UMeridianQuestSubsystem>()->CompleteObjective(Action.Quest, Action.ObjectiveId);
		}
		case EMeridianActionType::StartDialogue:
			return GameInstance->GetSubsystem<UMeridianDialogueSubsystem>()->StartDialogue(Action.Dialogue);
		case EMeridianActionType::Travel:
		{
			UMeridianTravelSubsystem* Travel = GameInstance->GetSubsystem<UMeridianTravelSubsystem>();
			const FMeridianResult Check = Travel->CanTravel(Action.WorldId);
			if (Check.Reason == EMeridianReason::WorldLocked)
			{
				if (const UMeridianWorldDefinition* Definition = Travel->FindWorldDefinition(Action.WorldId))
				{
					ActionFeedback(WorldContext, Definition->LockedExplanation, EMeridianFeedbackKind::Refusal);
				}
				return Check;
			}
			return Travel->RequestTravel(Action.WorldId, Action.ArrivalPointId);
		}
		case EMeridianActionType::RestoreAbilityCharges:
		{
			const UWorld* World = WorldContext->GetWorld();
			const APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
			const APawn* Pawn = Player ? Player->GetPawn() : nullptr;
			if (UMeridianAbilityComponent* Abilities = Pawn ? Pawn->FindComponentByClass<UMeridianAbilityComponent>() : nullptr)
			{
				Abilities->RestoreAllCharges();
			}
			return FMeridianResult::Ok();
		}
		case EMeridianActionType::SaveGame:
		{
			const FMeridianResult Result = GameInstance->GetSubsystem<UMeridianSaveSubsystem>()->SaveActiveProfile();
			if (Result.IsOk())
			{
				ActionFeedback(WorldContext, NSLOCTEXT("Meridian", "Saved", "Progress saved."), EMeridianFeedbackKind::Saved);
			}
			return Result;
		}
		case EMeridianActionType::ShowMessage:
			ActionFeedback(WorldContext, Action.Message);
			return FMeridianResult::Ok();
		case EMeridianActionType::GrantEvidence:
		{
			FMeridianSaveData* Profile = MeridianProfile::GetActive(WorldContext);
			if (!Profile)
			{
				return FMeridianResult::Fail(EMeridianReason::NoActiveProfile);
			}
			if (!MeridianIds::IsValidNamespacedId(Action.EvidenceId, TEXT("Evidence")))
			{
				return FMeridianResult::Fail(EMeridianReason::InvalidArgument, FString::Printf(TEXT("'%s' is not an Evidence.* ID"), *Action.EvidenceId.ToString()));
			}
			if (!Profile->Journal.EvidenceIds.Contains(Action.EvidenceId))
			{
				Profile->Journal.EvidenceIds.Add(Action.EvidenceId);
				ActionFeedback(WorldContext, NSLOCTEXT("Meridian", "ClueRecorded", "Clue recorded in the journal."), EMeridianFeedbackKind::Positive);
			}
			return FMeridianResult::Ok();
		}
		case EMeridianActionType::MovePlayer:
			MeridianNetwork::RecoverPlayer(WorldContext, Action.TargetLocation, Action.TargetYaw);
			return FMeridianResult::Ok();
		case EMeridianActionType::TrainInstallCarriage:
		case EMeridianActionType::TrainSetPassenger:
		{
			FMeridianSaveData* Profile = MeridianProfile::GetActive(WorldContext);
			if (!Profile)
			{
				return FMeridianResult::Fail(EMeridianReason::NoActiveProfile);
			}
			if (Action.Type == EMeridianActionType::TrainInstallCarriage)
			{
				return MeridianTrain::InstallCarriage(Profile->Train, Action.TrainId);
			}
			Profile->Train.PassengerStates.Add(Action.TrainId, Action.TrainValue);
			return FMeridianResult::Ok();
		}
		case EMeridianActionType::ShowEpilogue:
		{
			const FMeridianSaveData* Profile = MeridianProfile::GetActive(WorldContext);
			if (!Profile)
			{
				return FMeridianResult::Fail(EMeridianReason::NoActiveProfile);
			}
			const TArray<FText> Lines = MeridianEpilogue::Compose(*Profile);
			if (Lines.Num() == 0)
			{
				return FMeridianResult::Fail(EMeridianReason::InvalidArgument, TEXT("no ending chosen yet"));
			}
			GameInstance->GetSubsystem<UMeridianMenuSubsystem>()->ShowEpilogue(Lines);
			return FMeridianResult::Ok();
		}
		case EMeridianActionType::UnlockAbility:
		{
			FMeridianSaveData* Profile = MeridianProfile::GetActive(WorldContext);
			if (!Profile)
			{
				return FMeridianResult::Fail(EMeridianReason::NoActiveProfile);
			}
			if (!Action.AbilityId.IsValid() || !MeridianTags::GetAllAbilityIds().Contains(Action.AbilityId))
			{
				return FMeridianResult::Fail(EMeridianReason::AbilityUnknown, Action.AbilityId.ToString());
			}
			if (!Profile->Player.UnlockedAbilities.HasTagExact(Action.AbilityId))
			{
				Profile->Player.UnlockedAbilities.AddTag(Action.AbilityId);
				ActionFeedback(WorldContext, NSLOCTEXT("Meridian", "AbilityLearned", "New ability learned. Use it with [Ability]."), EMeridianFeedbackKind::Positive);
			}
			return FMeridianResult::Ok();
		}
		case EMeridianActionType::DistractDetector:
		{
			UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
			if (!World || Action.TargetTag.IsNone() || Action.DurationSeconds <= 0.0f)
			{
				return FMeridianResult::Fail(EMeridianReason::InvalidArgument, TEXT("DistractDetector needs a world, a target tag and a duration"));
			}
			for (TActorIterator<AMeridianSecurityDetector> It(World); It; ++It)
			{
				if (It->ActorHasTag(Action.TargetTag))
				{
					It->Distract(Action.TargetLocation, Action.DurationSeconds);
					if (!Action.Sound.IsNull())
					{
						GameInstance->GetSubsystem<UMeridianAudioSubsystem>()->PlayOneShot(Action.Sound, EMeridianAudioBus::Sfx);
					}
					return FMeridianResult::Ok();
				}
			}
			return FMeridianResult::Fail(EMeridianReason::InvalidArgument, FString::Printf(TEXT("no detector tagged %s"), *Action.TargetTag.ToString()));
		}
		case EMeridianActionType::BoardVehicle:
		{
			UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
			const APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
			AMeridianCharacter* Character = Player ? Cast<AMeridianCharacter>(Player->GetPawn()) : nullptr;
			if (!Character || Action.TargetTag.IsNone())
			{
				return FMeridianResult::Fail(EMeridianReason::InvalidArgument, TEXT("BoardVehicle needs the player and a target tag"));
			}
			for (TActorIterator<AMeridianVehicle> It(World); It; ++It)
			{
				if (It->ActorHasTag(Action.TargetTag))
				{
					return It->Board(Character);
				}
			}
			return FMeridianResult::Fail(EMeridianReason::InvalidArgument, FString::Printf(TEXT("no vehicle tagged %s"), *Action.TargetTag.ToString()));
		}
		case EMeridianActionType::OpenFieldBook:
		{
			const int64 Page = StaticEnum<EMeridianFieldBookTab>()->GetValueByName(Action.TargetTag);
			GameInstance->GetSubsystem<UMeridianMenuSubsystem>()->ShowFieldBook(
				Page == INDEX_NONE ? EMeridianFieldBookTab::Journal : static_cast<EMeridianFieldBookTab>(Page));
			return FMeridianResult::Ok();
		}
		}
		return FMeridianResult::Fail(EMeridianReason::InvalidArgument, TEXT("unknown action type"));
	}

	FMeridianResult ExecuteAll(const TArray<FMeridianGameplayAction>& Actions, const TArray<FMeridianDialogueCondition>& Conditions,
		const FText& ConditionFailedMessage, const UObject* WorldContext)
	{
		if (!ConditionsPass(Conditions, WorldContext))
		{
			ActionFeedback(WorldContext, ConditionFailedMessage.IsEmpty() ? ActionRefusalText(EMeridianReason::None) : ConditionFailedMessage,
				EMeridianFeedbackKind::Refusal);
			return FMeridianResult::Fail(EMeridianReason::InteractionRejected, TEXT("conditions not met"));
		}

		for (const FMeridianGameplayAction& Action : Actions)
		{
			const FMeridianResult Result = Execute(Action, WorldContext);
			if (Result.IsOk())
			{
				continue;
			}
			if (!Action.bRequired)
			{
				UE_LOG(LogMeridian, Verbose, TEXT("Optional action skipped: %s"), *Result.ToString());
				continue;
			}
			if (Result.Reason != EMeridianReason::WorldLocked) // locked gates already explained themselves
			{
				ActionFeedback(WorldContext, ActionRefusalText(Result.Reason), EMeridianFeedbackKind::Refusal);
			}
			return Result;
		}
		return FMeridianResult::Ok();
	}
}
