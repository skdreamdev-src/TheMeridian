#include "Train/MeridianTrainActors.h"
#include "Ability/MeridianAbilityEvents.h"
#include "Audio/MeridianAudioSubsystem.h"
#include "Core/MeridianGameplayTags.h"
#include "Core/MeridianProfileAccess.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Game/MeridianFeedbackSubsystem.h"
#include "Meridian.h"
#include "Save/MeridianSaveTypes.h"

namespace
{
	void TrainMessage(const UObject* WorldContext, const FText& Message, EMeridianFeedbackKind Kind = EMeridianFeedbackKind::Info)
	{
		const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
		const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
		if (UMeridianFeedbackSubsystem* Feedback = GameInstance ? GameInstance->GetSubsystem<UMeridianFeedbackSubsystem>() : nullptr)
		{
			Feedback->PushMessage(Message, Kind);
		}
	}
}

namespace MeridianTrainCommand
{
	EMeridianPowerPreset CyclePreset(const UObject* WorldContext)
	{
		FMeridianSaveData* Profile = MeridianProfile::GetActive(WorldContext);
		if (!Profile)
		{
			return EMeridianPowerPreset::Balanced;
		}
		const EMeridianPowerPreset Next = MeridianTrain::Next(MeridianTrain::GetPreset(Profile->Train));
		MeridianTrain::SetPreset(Profile->Train, Next);
		TrainMessage(WorldContext, MeridianTrain::Describe(Next));
		UE_LOG(LogMeridian, Log, TEXT("Train: power plan %s"), *StaticEnum<EMeridianPowerPreset>()->GetNameStringByValue(static_cast<int64>(Next)));
		return Next;
	}

	void SetPreset(const UObject* WorldContext, EMeridianPowerPreset Preset)
	{
		FMeridianSaveData* Profile = MeridianProfile::GetActive(WorldContext);
		if (!Profile)
		{
			return;
		}
		MeridianTrain::SetPreset(Profile->Train, Preset);
		TrainMessage(WorldContext, MeridianTrain::Describe(Preset));
		UE_LOG(LogMeridian, Log, TEXT("Train: power plan %s (Field Book)"), *StaticEnum<EMeridianPowerPreset>()->GetNameStringByValue(static_cast<int64>(Preset)));
	}

	FMeridianPowerPlan CurrentPlan(const UObject* WorldContext, EMeridianPowerPreset* OutPreset)
	{
		const FMeridianSaveData* Profile = MeridianProfile::GetActive(WorldContext);
		const EMeridianPowerPreset Preset = Profile ? MeridianTrain::GetPreset(Profile->Train) : EMeridianPowerPreset::Balanced;
		if (OutPreset)
		{
			*OutPreset = Preset;
		}
		return MeridianTrain::PlanFor(Preset);
	}
}

AMeridianPowerPanel::AMeridianPowerPanel()
{
	Prompt.ActionText = NSLOCTEXT("Meridian", "Switch", "Switch");
	Prompt.TargetName = NSLOCTEXT("Meridian", "PowerPanel", "Power panel");
}

FMeridianResult AMeridianPowerPanel::Interact_Implementation(AActor* Interactor)
{
	MeridianTrainCommand::CyclePreset(this);
	return MeridianActions::ExecuteAll(Actions, Conditions, ConditionFailedMessage, this);
}

FMeridianResult AMeridianPowerGate::Interact_Implementation(AActor* Interactor)
{
	if (!CanInteract_Implementation(Interactor))
	{
		return FMeridianResult::Fail(EMeridianReason::InteractionRejected, GetName());
	}
	if (!MeridianActions::ConditionsPass(Conditions, this))
	{
		TrainMessage(this, ConditionFailedMessage, EMeridianFeedbackKind::Refusal);
		return FMeridianResult::Fail(EMeridianReason::InteractionRejected, TEXT("conditions not met"));
	}
	FText Refusal;
	const FMeridianResult Power = MeridianTrain::Meets(MeridianTrainCommand::CurrentPlan(this), Needs, Refusal);
	if (!Power.IsOk())
	{
		TrainMessage(this, Refusal, EMeridianFeedbackKind::Refusal);
		return Power;
	}
	if (UMeridianAudioSubsystem* Audio = GetGameInstance() ? GetGameInstance()->GetSubsystem<UMeridianAudioSubsystem>() : nullptr)
	{
		Audio->PlayOneShot(SuccessSound, EMeridianAudioBus::Vehicle);
	}
	return MeridianActions::ExecuteAll(Actions, {}, FText::GetEmpty(), this);
}

void UMeridianTrainSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UMeridianAbilityEventSubsystem* Events = InWorld.GetSubsystem<UMeridianAbilityEventSubsystem>())
	{
		AbilityHandle = Events->OnAbilityUsed.AddUObject(this, &UMeridianTrainSubsystem::HandleWorldAbility);
	}
}

void UMeridianTrainSubsystem::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		if (UMeridianAbilityEventSubsystem* Events = World->GetSubsystem<UMeridianAbilityEventSubsystem>())
		{
			Events->OnAbilityUsed.Remove(AbilityHandle);
		}
	}
	Super::Deinitialize();
}

void UMeridianTrainSubsystem::HandleWorldAbility(FGameplayTag AbilityId, AActor* User, AActor* Target)
{
	if (AbilityId == MeridianTags::Ability_TrainCommand)
	{
		MeridianTrainCommand::CyclePreset(this);
	}
}
