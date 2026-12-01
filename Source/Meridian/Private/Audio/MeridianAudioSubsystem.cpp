#include "Audio/MeridianAudioSubsystem.h"
#include "AudioDevice.h"
#include "Components/AudioComponent.h"
#include "Core/MeridianProfileAccess.h"
#include "Engine/AssetManager.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
#include "Meridian.h"
#include "Quest/MeridianQuestSubsystem.h"
#include "Save/MeridianSaveSubsystem.h"
#include "Save/MeridianSaveTypes.h"
#include "Sound/SoundBase.h"
#include "World/MeridianTravelSubsystem.h"

namespace
{
	/** The same cue twice within this window plays once (a quest completion also completes an objective). */
	constexpr double OneShotDedupSeconds = 0.15;
	/** Volume changes smaller than this are not sent to the audio thread. */
	constexpr float VolumeEpsilon = 0.002f;

	void ReportAudio(const TCHAR* Operation, const FMeridianResult& Result)
	{
		if (!Result.IsOk())
		{
			UE_LOG(LogMeridian, Warning, TEXT("Audio: %s failed: %s"), Operation, *Result.ToString());
		}
	}
}

const TSoftObjectPtr<USoundBase>& UMeridianAudioConfig::GetUiSound(EMeridianUiSound Sound) const
{
	switch (Sound)
	{
	case EMeridianUiSound::Interact: return InteractSound;
	case EMeridianUiSound::Positive: return PositiveSound;
	case EMeridianUiSound::Refuse: return RefuseSound;
	case EMeridianUiSound::Save: return SaveSound;
	case EMeridianUiSound::GateTravel: return GateTravelSound;
	}
	return InteractSound;
}

void UMeridianAudioSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	UMeridianTravelSubsystem* Travel = Collection.InitializeDependency<UMeridianTravelSubsystem>();
	UMeridianFeedbackSubsystem* Feedback = Collection.InitializeDependency<UMeridianFeedbackSubsystem>();
	UMeridianQuestSubsystem* Quests = Collection.InitializeDependency<UMeridianQuestSubsystem>();
	Collection.InitializeDependency<UMeridianSaveSubsystem>();

	if (Travel)
	{
		Travel->OnTravelStarted.AddUniqueDynamic(this, &UMeridianAudioSubsystem::HandleTravelStarted);
	}
	if (Feedback)
	{
		Feedback->OnMessage.AddUniqueDynamic(this, &UMeridianAudioSubsystem::HandleFeedback);
	}
	if (Quests)
	{
		Quests->OnObjectiveCompleted.AddUniqueDynamic(this, &UMeridianAudioSubsystem::HandleObjectiveCompleted);
	}
	LoadAudioStatesFromAssetManager();
	bReady = true;
}

void UMeridianAudioSubsystem::Deinitialize()
{
	bReady = false;
	for (FMeridianActiveAudioLayer& Layer : ActiveLayers)
	{
		if (Layer.Component)
		{
			Layer.Component->Stop();
		}
	}
	ActiveLayers.Reset();
	Super::Deinitialize();
}

TStatId UMeridianAudioSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UMeridianAudioSubsystem, STATGROUP_Tickables);
}

void UMeridianAudioSubsystem::LoadAudioStatesFromAssetManager()
{
	UAssetManager* AssetManager = UAssetManager::GetIfInitialized();
	if (!AssetManager)
	{
		UE_LOG(LogMeridian, Warning, TEXT("Audio: Asset Manager not initialized; no audio states loaded."));
		return;
	}
	TArray<FPrimaryAssetId> Ids;
	AssetManager->GetPrimaryAssetIdList(UMeridianAudioStateDefinition::PrimaryAssetType, Ids);
	for (const FPrimaryAssetId& Id : Ids)
	{
		const TSoftObjectPtr<UMeridianAudioStateDefinition> SoftState(AssetManager->GetPrimaryAssetPath(Id));
		if (UMeridianAudioStateDefinition* State = SoftState.LoadSynchronous())
		{
			ReportAudio(TEXT("Register"), RegisterAudioState(State));
		}
		else
		{
			UE_LOG(LogMeridian, Error, TEXT("Audio: failed to load audio state %s"), *Id.ToString());
		}
	}
	UE_LOG(LogMeridian, Log, TEXT("Audio: %d audio state(s) registered."), AudioStates.Num());
}

FMeridianResult UMeridianAudioSubsystem::RegisterAudioState(UMeridianAudioStateDefinition* State)
{
	if (!State)
	{
		return FMeridianResult::Fail(EMeridianReason::InvalidArgument, TEXT("null audio state"));
	}
	const FMeridianResult Valid = State->Validate();
	if (!Valid.IsOk())
	{
		return Valid;
	}
	AudioStates.Add(State->AudioStateId, State);
	return FMeridianResult::Ok();
}

const UMeridianAudioStateDefinition* UMeridianAudioSubsystem::FindAudioState(FName AudioStateId) const
{
	const TObjectPtr<UMeridianAudioStateDefinition>* Found = AudioStates.Find(AudioStateId);
	return Found ? Found->Get() : nullptr;
}

const UMeridianAudioStateDefinition* UMeridianAudioSubsystem::FindWorldAudioState(FGameplayTag WorldId) const
{
	const UMeridianAudioStateDefinition* Best = nullptr;
	for (const TPair<FName, TObjectPtr<UMeridianAudioStateDefinition>>& Pair : AudioStates)
	{
		if (Pair.Value && Pair.Value->bWorldDefault && Pair.Value->WorldId == WorldId && (!Best || Pair.Key.LexicalLess(Best->AudioStateId)))
		{
			Best = Pair.Value;
		}
	}
	return Best;
}

FMeridianResult UMeridianAudioSubsystem::SetAudioState(FName AudioStateId)
{
	const UMeridianAudioStateDefinition* State = FindAudioState(AudioStateId);
	if (!State)
	{
		return FMeridianResult::Fail(EMeridianReason::AudioStateUnknown, FString::Printf(TEXT("no audio state %s"), *AudioStateId.ToString()));
	}
	if (Crossfader.GetCurrentStateId() == AudioStateId)
	{
		return FMeridianResult::Ok();
	}
	// Resolve the sounds now, at the transition, rather than inside the per-frame update.
	for (const FMeridianAudioLayerDef& Layer : State->Layers)
	{
		const FSoftObjectPath Path = Layer.Sound.ToSoftObjectPath();
		if (!LoadedSounds.Contains(Path))
		{
			USoundBase* Sound = Layer.Sound.LoadSynchronous();
			if (!Sound)
			{
				UE_LOG(LogMeridian, Warning, TEXT("Audio: %s layer %s: sound %s could not be loaded; the layer stays silent."),
					*AudioStateId.ToString(), *Layer.LayerId.ToString(), *Path.ToString());
			}
			LoadedSounds.Add(Path, Sound);
		}
	}
	Crossfader.TransitionTo(State, FPlatformTime::Seconds());
	UE_LOG(LogMeridian, Log, TEXT("Audio: transition to %s"), *AudioStateId.ToString());
	return FMeridianResult::Ok();
}

FMeridianResult UMeridianAudioSubsystem::EnterWorld(FGameplayTag WorldId)
{
	const UMeridianAudioStateDefinition* State = FindWorldAudioState(WorldId);
	if (!State)
	{
		return FMeridianResult::Fail(EMeridianReason::AudioStateUnknown, FString::Printf(TEXT("world %s has no audio state"), *WorldId.ToString()));
	}
	// A new world starts calm; an alert belongs to the map that raised it.
	bSecurityAlert = false;
	StateBeforeAlert = NAME_None;
	return SetAudioState(State->AudioStateId);
}

void UMeridianAudioSubsystem::SetSecurityAlert(bool bAlert)
{
	if (bAlert == bSecurityAlert)
	{
		return;
	}
	bSecurityAlert = bAlert;
	if (bAlert)
	{
		const UMeridianAudioStateDefinition* Current = FindAudioState(GetCurrentStateId());
		if (Current && !Current->AlertStateId.IsNone() && FindAudioState(Current->AlertStateId))
		{
			StateBeforeAlert = Current->AudioStateId;
			SetAudioState(Current->AlertStateId);
		}
	}
	else if (!StateBeforeAlert.IsNone())
	{
		const FName Calm = StateBeforeAlert;
		StateBeforeAlert = NAME_None;
		SetAudioState(Calm);
	}
}

void UMeridianAudioSubsystem::StopWorldAudio()
{
	Crossfader.TransitionTo(nullptr, FPlatformTime::Seconds());
}

bool UMeridianAudioSubsystem::HasAudioDevice() const
{
	const UWorld* World = GetPlaybackWorld();
	return GEngine && GEngine->UseSound() && World && World->GetAudioDeviceRaw() != nullptr;
}

UWorld* UMeridianAudioSubsystem::GetPlaybackWorld() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetWorld() : nullptr;
}

float UMeridianAudioSubsystem::BusVolume(EMeridianAudioBus Bus) const
{
	const FMeridianSaveData* Profile = MeridianProfile::GetActive(this);
	return MeridianAudio::GetBusVolume(Profile ? Profile->Settings.Audio : FallbackSettings, Bus);
}

void UMeridianAudioSubsystem::Tick(float DeltaTime)
{
	UpdateLayers(FPlatformTime::Seconds());
}

void UMeridianAudioSubsystem::UpdateLayers(double Now)
{
	const TArray<FMeridianAudioLayerGain> Gains = Crossfader.Evaluate(Now);
	UWorld* World = GetPlaybackWorld();
	const bool bDevice = HasAudioDevice();
	if (!bDevice && !bLoggedNoDevice && Gains.Num() > 0)
	{
		bLoggedNoDevice = true;
		UE_LOG(LogMeridian, Log, TEXT("Audio: no audio device; world audio runs logically only."));
	}

	// Stop layers that have faded out completely.
	for (int32 Index = ActiveLayers.Num() - 1; Index >= 0; --Index)
	{
		const FMeridianActiveAudioLayer& Layer = ActiveLayers[Index];
		const bool bStillPlaying = Gains.ContainsByPredicate([&Layer](const FMeridianAudioLayerGain& Gain)
		{
			return Gain.LayerId == Layer.LayerId && Gain.Sound == Layer.Sound;
		});
		if (!bStillPlaying)
		{
			if (Layer.Component)
			{
				Layer.Component->Stop();
			}
			ActiveLayers.RemoveAt(Index);
		}
	}

	for (const FMeridianAudioLayerGain& Gain : Gains)
	{
		FMeridianActiveAudioLayer* Layer = ActiveLayers.FindByPredicate([&Gain](const FMeridianActiveAudioLayer& Active)
		{
			return Active.LayerId == Gain.LayerId && Active.Sound == Gain.Sound;
		});
		if (!Layer)
		{
			Layer = &ActiveLayers.AddDefaulted_GetRef();
			Layer->LayerId = Gain.LayerId;
			Layer->Sound = Gain.Sound;
			Layer->Bus = Gain.Bus;
			Layer->PlaybackSerial = NextPlaybackSerial++;
		}
		Layer->Gain = Gain.Gain;

		// (Re)create the component if there is a device but no live component (first frame, or a device that appeared).
		if (bDevice && World && !Layer->Component)
		{
			const TObjectPtr<USoundBase>* Sound = LoadedSounds.Find(Gain.Sound);
			if (Sound && *Sound)
			{
				Layer->Component = UGameplayStatics::CreateSound2D(World, *Sound, 0.0f, 1.0f, 0.0f, nullptr,
					/*bPersistAcrossLevelTransition*/ true, /*bAutoDestroy*/ false);
				if (Layer->Component)
				{
					Layer->Component->Play();
					Layer->AppliedVolume = 0.0f;
				}
			}
		}

		const float Applied = FMath::Clamp(Gain.Gain * BusVolume(Gain.Bus), 0.0f, 1.0f);
		if (FMath::Abs(Applied - Layer->AppliedVolume) > VolumeEpsilon || (Applied == 0.0f && Layer->AppliedVolume != 0.0f))
		{
			Layer->AppliedVolume = Applied;
			if (Layer->Component)
			{
				Layer->Component->SetVolumeMultiplier(Applied);
			}
		}
	}
}

TArray<FMeridianAudioLayerStatus> UMeridianAudioSubsystem::GetLayerStatus() const
{
	TArray<FMeridianAudioLayerStatus> Status;
	for (const FMeridianActiveAudioLayer& Layer : ActiveLayers)
	{
		FMeridianAudioLayerStatus& Entry = Status.AddDefaulted_GetRef();
		Entry.LayerId = Layer.LayerId;
		Entry.Sound = Layer.Sound;
		Entry.Bus = Layer.Bus;
		Entry.Gain = Layer.Gain;
		Entry.AppliedVolume = FMath::Max(Layer.AppliedVolume, 0.0f);
		Entry.PlaybackSerial = Layer.PlaybackSerial;
		Entry.bHasAudioComponent = Layer.Component != nullptr;
		Entry.bComponentPlaying = Layer.Component && Layer.Component->IsPlaying();
	}
	return Status;
}

void UMeridianAudioSubsystem::PlayUiSound(EMeridianUiSound Sound)
{
	const UMeridianAudioConfig* Config = GetDefault<UMeridianAudioConfig>();
	PlayOneShot(Config->GetUiSound(Sound), Sound == EMeridianUiSound::GateTravel ? EMeridianAudioBus::Sfx : EMeridianAudioBus::Ui);
}

void UMeridianAudioSubsystem::PlayOneShot(const TSoftObjectPtr<USoundBase>& SoftSound, EMeridianAudioBus Bus)
{
	if (SoftSound.IsNull())
	{
		return;
	}
	const FName Name(*SoftSound.GetAssetName());
	const double Now = FPlatformTime::Seconds();
	if (const double* Last = LastOneShotTime.Find(Name); Last && Now - *Last < OneShotDedupSeconds)
	{
		return;
	}
	LastOneShotTime.Add(Name, Now);
	OneShotHistory.Add(Name);

	USoundBase* Sound = SoftSound.LoadSynchronous();
	UWorld* World = GetPlaybackWorld();
	if (!Sound || !World || !HasAudioDevice())
	{
		return;
	}
	const float Volume = BusVolume(Bus);
	if (Volume > 0.0f)
	{
		UGameplayStatics::PlaySound2D(World, Sound, Volume);
	}
}

void UMeridianAudioSubsystem::HandleTravelStarted(const FMeridianTravelContext& Context)
{
	PlayUiSound(EMeridianUiSound::GateTravel);
	// Begin the crossfade as the gate opens; the shared theme carries on through the load.
	if (FindWorldAudioState(Context.ToWorldId))
	{
		ReportAudio(TEXT("TravelCrossfade"), EnterWorld(Context.ToWorldId));
	}
}

void UMeridianAudioSubsystem::HandleFeedback(const FText& Message, EMeridianFeedbackKind Kind)
{
	switch (Kind)
	{
	case EMeridianFeedbackKind::Positive: PlayUiSound(EMeridianUiSound::Positive); break;
	case EMeridianFeedbackKind::Refusal: PlayUiSound(EMeridianUiSound::Refuse); break;
	case EMeridianFeedbackKind::Saved: PlayUiSound(EMeridianUiSound::Save); break;
	case EMeridianFeedbackKind::Info: break;
	}
}

void UMeridianAudioSubsystem::HandleObjectiveCompleted(FName QuestId, FName ObjectiveId)
{
	PlayUiSound(EMeridianUiSound::Positive);
}
