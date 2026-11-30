#pragma once

#include "CoreMinimal.h"
#include "Audio/MeridianAudioStateDefinition.h"

struct FMeridianAudioSettings;

/** Gain of one layer at a moment in time, ready to apply to its audio component. */
struct MERIDIAN_API FMeridianAudioLayerGain
{
	FName LayerId;
	EMeridianAudioBus Bus = EMeridianAudioBus::Ambience;
	FSoftObjectPath Sound;
	/** Transition gain x layer volume, 0-1. Player sliders are applied separately (GetBusVolume). */
	float Gain = 0.0f;
};

/**
 * World audio transitions without hard cuts (Hub design: "Gate travel must crossfade music and
 * ambience without hard cuts"):
 *  - Layers of the new state fade in over its FadeInSeconds; layers that are not in the new state fade
 *    out over the outgoing state's FadeOutSeconds.
 *  - A layer present in both states (same LayerId and Sound) keeps playing and ramps to its new volume.
 *  - Interrupting a transition starts every ramp from the layer's current gain, so gain never jumps.
 *  - Curves are equal-power (sine in, cosine out) so a crossfade does not dip in loudness.
 * Time is passed in explicitly (game or audio time), so the logic is testable without a world.
 */
class MERIDIAN_API FMeridianAudioCrossfader
{
public:
	/** Begins a transition at Now. Null fades everything out. */
	void TransitionTo(const UMeridianAudioStateDefinition* NewState, double Now);

	/** Layer gains at Now. Layers that have fully faded out are dropped (their sounds can be stopped). */
	TArray<FMeridianAudioLayerGain> Evaluate(double Now);

	bool IsTransitioning(double Now) const;

	FName GetCurrentStateId() const { return CurrentStateId; }

private:
	struct FRamp
	{
		FName LayerId;
		EMeridianAudioBus Bus = EMeridianAudioBus::Ambience;
		FSoftObjectPath Sound;
		float StartGain = 0.0f;
		float EndGain = 0.0f;
		double StartTime = 0.0;
		double Duration = 0.0;
	};

	static float GainAt(const FRamp& Ramp, double Now);

	TArray<FRamp> Ramps;
	FName CurrentStateId;
	float CurrentFadeOutSeconds = 0.0f;
};

namespace MeridianAudio
{
	/** Player slider volume for a bus: Master x category, each clamped to 0-1. */
	MERIDIAN_API float GetBusVolume(const FMeridianAudioSettings& Settings, EMeridianAudioBus Bus);
}
