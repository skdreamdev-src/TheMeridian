#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tickable.h"
#include "Audio/MeridianAudioMix.h"
#include "Core/MeridianResult.h"
#include "Save/MeridianSaveTypes.h"
#include "Game/MeridianFeedbackSubsystem.h"
#include "World/MeridianTravelTypes.h"
#include "MeridianAudioSubsystem.generated.h"

class UAudioComponent;
class USoundBase;

/** Interface cues (Docs/AUDIO_REGISTER.csv; sounds set in DefaultGame.ini, UMeridianAudioConfig). */
UENUM(BlueprintType)
enum class EMeridianUiSound : uint8
{
	Interact,
	Positive,
	Refuse,
	Save,
	GateTravel
};

/** Project audio configuration: interface cues. Edit in Project Settings > Game > Meridian Audio. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Meridian Audio"))
class MERIDIAN_API UMeridianAudioConfig : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(Config, EditAnywhere, Category = "Interface")
	TSoftObjectPtr<USoundBase> InteractSound;

	UPROPERTY(Config, EditAnywhere, Category = "Interface")
	TSoftObjectPtr<USoundBase> PositiveSound;

	UPROPERTY(Config, EditAnywhere, Category = "Interface")
	TSoftObjectPtr<USoundBase> RefuseSound;

	UPROPERTY(Config, EditAnywhere, Category = "Interface")
	TSoftObjectPtr<USoundBase> SaveSound;

	UPROPERTY(Config, EditAnywhere, Category = "Gates")
	TSoftObjectPtr<USoundBase> GateTravelSound;

	const TSoftObjectPtr<USoundBase>& GetUiSound(EMeridianUiSound Sound) const;
};

/** One playing world-audio layer, for the debug HUD, tests and the autoplay. */
USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianAudioLayerStatus
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Audio")
	FName LayerId;

	UPROPERTY(BlueprintReadOnly, Category = "Audio")
	FSoftObjectPath Sound;

	UPROPERTY(BlueprintReadOnly, Category = "Audio")
	EMeridianAudioBus Bus = EMeridianAudioBus::Ambience;

	/** Crossfade gain x layer volume (before the player's sliders). */
	UPROPERTY(BlueprintReadOnly, Category = "Audio")
	float Gain = 0.0f;

	/** Gain x player bus volume: the volume given to the audio component. */
	UPROPERTY(BlueprintReadOnly, Category = "Audio")
	float AppliedVolume = 0.0f;

	/** Changes only when the layer (re)starts playing. Unchanged across a world transition = the layer never restarted. */
	UPROPERTY(BlueprintReadOnly, Category = "Audio")
	int32 PlaybackSerial = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Audio")
	bool bHasAudioComponent = false;

	UPROPERTY(BlueprintReadOnly, Category = "Audio")
	bool bComponentPlaying = false;
};

/** Internal: a layer's audio component (kept referenced here so it survives level transitions). */
USTRUCT()
struct FMeridianActiveAudioLayer
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<UAudioComponent> Component;

	FName LayerId;
	FSoftObjectPath Sound;
	EMeridianAudioBus Bus = EMeridianAudioBus::Ambience;
	float Gain = 0.0f;
	float AppliedVolume = -1.0f;
	int32 PlaybackSerial = 0;
};

/**
 * World audio (ProjectBrief/TECHNICAL/04_Audio_Implementation.md, decision 0004):
 *  - each world's audio state (UMeridianAudioStateDefinition) plays as looping 2D layers that persist across
 *    level transitions;
 *  - portal travel starts the crossfade to the destination's state as the gate opens; layers shared by both
 *    states (the Meridian theme) keep playing and only change volume (FMeridianAudioCrossfader);
 *  - the player's bus sliders (profile settings) apply every frame;
 *  - interface cues follow feedback messages, objectives, interaction and gate travel.
 * Works without an audio device (-nosound): the logical state still runs, so it stays testable.
 */
UCLASS()
class MERIDIAN_API UMeridianAudioSubsystem : public UGameInstanceSubsystem, public FTickableGameObject
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// FTickableGameObject
	virtual void Tick(float DeltaTime) override;
	virtual ETickableTickType GetTickableTickType() const override { return ETickableTickType::Conditional; }
	virtual bool IsTickable() const override { return bReady; }
	virtual bool IsTickableWhenPaused() const override { return true; }
	virtual TStatId GetStatId() const override;

	/** Crossfades to an audio state by ID. Re-entering the current state does nothing. */
	UFUNCTION(BlueprintCallable, Category = "Meridian|Audio")
	FMeridianResult SetAudioState(FName AudioStateId);

	/** Crossfades to the audio state of a world (see FindWorldAudioState). */
	UFUNCTION(BlueprintCallable, Category = "Meridian|Audio")
	FMeridianResult EnterWorld(FGameplayTag WorldId);

	/**
	 * Security alert on/off (UMeridianStealthSubsystem): switches to the current state's AlertStateId variant and
	 * back. Shared layers (the rain bed) carry on; only the difference crossfades.
	 */
	void SetSecurityAlert(bool bAlert);

	bool IsSecurityAlert() const { return bSecurityAlert; }

	/** Fades all world audio out (menus, credits). */
	UFUNCTION(BlueprintCallable, Category = "Meridian|Audio")
	void StopWorldAudio();

	UFUNCTION(BlueprintCallable, Category = "Meridian|Audio")
	void PlayUiSound(EMeridianUiSound Sound);

	/** Plays a non-spatial one-shot on a bus (ability cues, ...). Null or unset sounds are ignored. */
	void PlayOneShot(const TSoftObjectPtr<USoundBase>& Sound, EMeridianAudioBus Bus);

	UFUNCTION(BlueprintPure, Category = "Meridian|Audio")
	FName GetCurrentStateId() const { return Crossfader.GetCurrentStateId(); }

	UFUNCTION(BlueprintPure, Category = "Meridian|Audio")
	TArray<FMeridianAudioLayerStatus> GetLayerStatus() const;

	/** True when the engine has an audio device (false with -nosound). */
	UFUNCTION(BlueprintPure, Category = "Meridian|Audio")
	bool HasAudioDevice() const;

	/** Bus settings used while no profile is active (main menu); the active profile's settings win otherwise. */
	void SetFallbackSettings(const FMeridianAudioSettings& Settings) { FallbackSettings = Settings; }

	/** Asset names of every one-shot played this session, in order (tests and autoplay). */
	const TArray<FName>& GetOneShotHistory() const { return OneShotHistory; }

	/** Registers a state (the Asset Manager scan does this at startup). */
	FMeridianResult RegisterAudioState(UMeridianAudioStateDefinition* State);

	const UMeridianAudioStateDefinition* FindAudioState(FName AudioStateId) const;

	/** The world's audio state: the registered world-default state with that WorldId (lowest AudioStateId if several). */
	const UMeridianAudioStateDefinition* FindWorldAudioState(FGameplayTag WorldId) const;

private:
	void LoadAudioStatesFromAssetManager();
	void UpdateLayers(double Now);
	float BusVolume(EMeridianAudioBus Bus) const;
	UWorld* GetPlaybackWorld() const;

	UFUNCTION()
	void HandleTravelStarted(const FMeridianTravelContext& Context);

	UFUNCTION()
	void HandleFeedback(const FText& Message, EMeridianFeedbackKind Kind);

	UFUNCTION()
	void HandleObjectiveCompleted(FName QuestId, FName ObjectiveId);

	UPROPERTY()
	TMap<FName, TObjectPtr<UMeridianAudioStateDefinition>> AudioStates;

	UPROPERTY()
	TArray<FMeridianActiveAudioLayer> ActiveLayers;

	/** Loaded sounds of the states in use (soft references resolved once). */
	UPROPERTY()
	TMap<FSoftObjectPath, TObjectPtr<USoundBase>> LoadedSounds;

	FMeridianAudioCrossfader Crossfader;
	FMeridianAudioSettings FallbackSettings;
	TArray<FName> OneShotHistory;
	TMap<FName, double> LastOneShotTime;
	int32 NextPlaybackSerial = 1;
	bool bReady = false;
	bool bLoggedNoDevice = false;
	bool bSecurityAlert = false;
	FName StateBeforeAlert;
};
