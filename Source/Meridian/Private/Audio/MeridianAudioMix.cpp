#include "Audio/MeridianAudioMix.h"
#include "Save/MeridianSaveTypes.h"

float FMeridianAudioCrossfader::GainAt(const FRamp& Ramp, double Now)
{
	if (Ramp.Duration <= 0.0 || Now >= Ramp.StartTime + Ramp.Duration)
	{
		return Ramp.EndGain;
	}
	if (Now <= Ramp.StartTime)
	{
		return Ramp.StartGain;
	}
	const float Alpha = static_cast<float>((Now - Ramp.StartTime) / Ramp.Duration);
	// Equal-power shape: rising ramps follow sin, falling ramps follow cos. Both start at StartGain.
	const float Shape = Ramp.EndGain >= Ramp.StartGain
		? FMath::Sin(Alpha * UE_HALF_PI)
		: 1.0f - FMath::Cos(Alpha * UE_HALF_PI);
	return Ramp.StartGain + (Ramp.EndGain - Ramp.StartGain) * Shape;
}

void FMeridianAudioCrossfader::TransitionTo(const UMeridianAudioStateDefinition* NewState, double Now)
{
	TArray<FRamp> Next;

	// Current gain of every playing layer, so new ramps start exactly where the old ones are.
	auto FindPlaying = [this](FName LayerId, const FSoftObjectPath& Sound) -> const FRamp*
	{
		return Ramps.FindByPredicate([&](const FRamp& Ramp) { return Ramp.LayerId == LayerId && Ramp.Sound == Sound; });
	};

	if (NewState)
	{
		for (const FMeridianAudioLayerDef& Layer : NewState->Layers)
		{
			FRamp Ramp;
			Ramp.LayerId = Layer.LayerId;
			Ramp.Bus = Layer.Bus;
			Ramp.Sound = Layer.Sound.ToSoftObjectPath();
			const FRamp* Playing = FindPlaying(Ramp.LayerId, Ramp.Sound);
			Ramp.StartGain = Playing ? GainAt(*Playing, Now) : 0.0f;
			Ramp.EndGain = FMath::Clamp(Layer.Volume, 0.0f, 1.0f);
			Ramp.StartTime = Now;
			Ramp.Duration = NewState->FadeInSeconds;
			Next.Add(Ramp);
		}
	}

	// Everything still audible that the new state does not contain fades out.
	for (const FRamp& Old : Ramps)
	{
		const bool bKept = Next.ContainsByPredicate([&](const FRamp& Ramp) { return Ramp.LayerId == Old.LayerId && Ramp.Sound == Old.Sound; });
		const float Gain = GainAt(Old, Now);
		if (!bKept && Gain > 0.0f)
		{
			FRamp Out = Old;
			Out.StartGain = Gain;
			Out.EndGain = 0.0f;
			Out.StartTime = Now;
			Out.Duration = CurrentFadeOutSeconds;
			Next.Add(Out);
		}
	}

	Ramps = MoveTemp(Next);
	CurrentStateId = NewState ? NewState->AudioStateId : NAME_None;
	CurrentFadeOutSeconds = NewState ? NewState->FadeOutSeconds : 0.0f;
}

TArray<FMeridianAudioLayerGain> FMeridianAudioCrossfader::Evaluate(double Now)
{
	TArray<FMeridianAudioLayerGain> Gains;
	Ramps.RemoveAll([Now](const FRamp& Ramp) { return Ramp.EndGain <= 0.0f && GainAt(Ramp, Now) <= 0.0f; });
	for (const FRamp& Ramp : Ramps)
	{
		FMeridianAudioLayerGain& Gain = Gains.AddDefaulted_GetRef();
		Gain.LayerId = Ramp.LayerId;
		Gain.Bus = Ramp.Bus;
		Gain.Sound = Ramp.Sound;
		Gain.Gain = GainAt(Ramp, Now);
	}
	return Gains;
}

bool FMeridianAudioCrossfader::IsTransitioning(double Now) const
{
	return Ramps.ContainsByPredicate([Now](const FRamp& Ramp) { return Ramp.Duration > 0.0 && Now < Ramp.StartTime + Ramp.Duration; });
}

namespace MeridianAudio
{
	float GetBusVolume(const FMeridianAudioSettings& Settings, EMeridianAudioBus Bus)
	{
		float Category = 1.0f;
		switch (Bus)
		{
		case EMeridianAudioBus::Music:    Category = Settings.MusicVolume; break;
		case EMeridianAudioBus::Ambience: Category = Settings.AmbienceVolume; break;
		case EMeridianAudioBus::Sfx:      Category = Settings.SfxVolume; break;
		case EMeridianAudioBus::Ui:       Category = Settings.UiVolume; break;
		case EMeridianAudioBus::Dialogue: Category = Settings.DialogueVolume; break;
		case EMeridianAudioBus::Vehicle:  Category = Settings.VehicleVolume; break;
		case EMeridianAudioBus::Creature: Category = Settings.CreatureVolume; break;
		}
		return FMath::Clamp(Settings.MasterVolume, 0.0f, 1.0f) * FMath::Clamp(Category, 0.0f, 1.0f);
	}
}
