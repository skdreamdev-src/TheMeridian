#include "Tests/MeridianSliceFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Audio/MeridianAudioMix.h"
#include "Audio/MeridianAudioStateDefinition.h"
#include "Save/MeridianSaveTypes.h"

namespace MeridianAudioTest
{
	using MeridianSlice::Layer;
	inline UMeridianAudioStateDefinition* MakeState(const TCHAR* StateId, FGameplayTag WorldId, TArray<FMeridianAudioLayerDef> Layers, float FadeIn, float FadeOut)
	{
		return MeridianSlice::MakeAudioState(StateId, WorldId, MoveTemp(Layers), FadeIn, FadeOut);
	}
	inline UMeridianAudioStateDefinition* MakeHub() { return MeridianSlice::MakeHubAudio(); }
	inline UMeridianAudioStateDefinition* MakeEchoes() { return MeridianSlice::MakeEchoesAudio(); }

	/** Gain of LayerId, or -1 if the layer is not playing. */
	float GainOf(const TArray<FMeridianAudioLayerGain>& Gains, const TCHAR* LayerId)
	{
		const FMeridianAudioLayerGain* Found = Gains.FindByPredicate([LayerId](const FMeridianAudioLayerGain& Gain) { return Gain.LayerId == FName(LayerId); });
		return Found ? Found->Gain : -1.0f;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianAudioDefinitionTest, "Meridian.Audio.DefinitionValidation", MERIDIAN_TEST_FLAGS)
bool FMeridianAudioDefinitionTest::RunTest(const FString& Parameters)
{
	using namespace MeridianTest;
	using namespace MeridianAudioTest;
	ExpectResult(*this, TEXT("hub state valid"), MakeHub()->Validate(), EMeridianReason::None);

	UMeridianAudioStateDefinition* State = MakeHub();
	State->Layers.Reset();
	ExpectResult(*this, TEXT("silent state"), State->Validate(), EMeridianReason::InvalidArgument);

	State = MakeHub();
	State->Layers[1].LayerId = State->Layers[0].LayerId;
	ExpectResult(*this, TEXT("duplicate layer"), State->Validate(), EMeridianReason::InvalidArgument);

	State = MakeHub();
	State->Layers[0].Sound.Reset();
	ExpectResult(*this, TEXT("layer without sound"), State->Validate(), EMeridianReason::InvalidArgument);

	State = MakeHub();
	State->AudioStateId = TEXT("Concourse");
	ExpectResult(*this, TEXT("bad state ID"), State->Validate(), EMeridianReason::InvalidArgument);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianAudioCrossfadeTest, "Meridian.Audio.CrossfadeWithoutHardCuts", MERIDIAN_TEST_FLAGS)
bool FMeridianAudioCrossfadeTest::RunTest(const FString& Parameters)
{
	using namespace MeridianAudioTest;
	const UMeridianAudioStateDefinition* Hub = MakeHub();
	const UMeridianAudioStateDefinition* Echoes = MakeEchoes();
	FMeridianAudioCrossfader Mixer;

	// Hub fades in from silence (2 s, sine curve).
	Mixer.TransitionTo(Hub, 0.0);
	TestEqual(TEXT("hub bed starts silent"), GainOf(Mixer.Evaluate(0.0), TEXT("Bed")), 0.0f);
	TestEqual(TEXT("hub bed half-way = 0.8*sin(pi/4)"), GainOf(Mixer.Evaluate(1.0), TEXT("Bed")), 0.8f * FMath::Sin(UE_PI / 4.0f), 0.001f);
	TArray<FMeridianAudioLayerGain> Gains = Mixer.Evaluate(2.0);
	TestEqual(TEXT("hub bed full"), GainOf(Gains, TEXT("Bed")), 0.8f, 0.001f);
	TestEqual(TEXT("theme full"), GainOf(Gains, TEXT("Theme")), 0.6f, 0.001f);
	TestFalse(TEXT("settled"), Mixer.IsTransitioning(2.0));

	// Portal to Echoes at t=10: hub bed fades out over 3 s, canopy in over 4 s, the shared theme ramps 0.6 -> 0.4.
	Mixer.TransitionTo(Echoes, 10.0);
	TestTrue(TEXT("transitioning"), Mixer.IsTransitioning(10.0));
	Gains = Mixer.Evaluate(10.0);
	TestEqual(TEXT("no jump: bed continues at 0.8"), GainOf(Gains, TEXT("Bed")), 0.8f, 0.001f);
	TestEqual(TEXT("no jump: theme continues at 0.6"), GainOf(Gains, TEXT("Theme")), 0.6f, 0.001f);
	TestEqual(TEXT("canopy starts silent"), GainOf(Gains, TEXT("Canopy")), 0.0f, 0.001f);

	Gains = Mixer.Evaluate(11.0);
	TestEqual(TEXT("bed 1 s into 3 s fade-out = 0.8*cos(pi/6)"), GainOf(Gains, TEXT("Bed")), 0.8f * FMath::Cos(UE_PI / 6.0f), 0.001f);
	TestEqual(TEXT("canopy 1 s into 4 s fade-in = sin(pi/8)"), GainOf(Gains, TEXT("Canopy")), FMath::Sin(UE_PI / 8.0f), 0.001f);

	bool bThemeAlwaysPlaying = true;
	for (double Time = 10.0; Time <= 14.0; Time += 0.25)
	{
		const float Theme = GainOf(Mixer.Evaluate(Time), TEXT("Theme"));
		bThemeAlwaysPlaying &= Theme >= 0.4f - 0.001f && Theme <= 0.6f + 0.001f;
	}
	TestTrue(TEXT("shared theme never restarts or drops below its target"), bThemeAlwaysPlaying);

	TestEqual(TEXT("hub bed removed after its fade"), GainOf(Mixer.Evaluate(13.0), TEXT("Bed")), -1.0f);
	Gains = Mixer.Evaluate(14.0);
	TestEqual(TEXT("canopy full"), GainOf(Gains, TEXT("Canopy")), 1.0f, 0.001f);
	TestEqual(TEXT("theme at echoes volume"), GainOf(Gains, TEXT("Theme")), 0.4f, 0.001f);
	TestFalse(TEXT("settled in echoes"), Mixer.IsTransitioning(14.0));
	TestEqual(TEXT("current state"), Mixer.GetCurrentStateId(), FName(TEXT("Audio.W01.CanopyApproach")));

	// Interrupt a transition half-way: every gain continues from where it was.
	Mixer.TransitionTo(Hub, 20.0);
	const TArray<FMeridianAudioLayerGain> BeforeInterrupt = Mixer.Evaluate(21.0);
	Mixer.TransitionTo(Echoes, 21.0);
	const TArray<FMeridianAudioLayerGain> AfterInterrupt = Mixer.Evaluate(21.0);
	for (const TCHAR* LayerId : { TEXT("Bed"), TEXT("Canopy"), TEXT("Theme") })
	{
		TestEqual(FString::Printf(TEXT("interrupt keeps %s continuous"), LayerId),
			GainOf(AfterInterrupt, LayerId), GainOf(BeforeInterrupt, LayerId), 0.001f);
	}

	// Fade everything out.
	Mixer.TransitionTo(nullptr, 30.0);
	TestTrue(TEXT("still audible right after"), Mixer.Evaluate(30.0).Num() > 0);
	TestEqual(TEXT("silent after the fade-out"), Mixer.Evaluate(40.0).Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianAudioEqualPowerTest, "Meridian.Audio.EqualPowerAndSliders", MERIDIAN_TEST_FLAGS)
bool FMeridianAudioEqualPowerTest::RunTest(const FString& Parameters)
{
	using namespace MeridianAudioTest;
	const UMeridianAudioStateDefinition* A = MakeState(TEXT("Audio.Test.A"), MeridianTags::World_W00_Meridian,
		{ Layer(TEXT("A"), EMeridianAudioBus::Music, TEXT("SW_A"), 1.0f) }, 2.0f, 2.0f);
	const UMeridianAudioStateDefinition* B = MakeState(TEXT("Audio.Test.B"), MeridianTags::World_W00_Meridian,
		{ Layer(TEXT("B"), EMeridianAudioBus::Music, TEXT("SW_B"), 1.0f) }, 2.0f, 2.0f);

	FMeridianAudioCrossfader Mixer;
	Mixer.TransitionTo(A, 0.0);
	Mixer.TransitionTo(B, 5.0);
	bool bConstantPower = true;
	for (double Time = 5.0; Time <= 7.0; Time += 0.1)
	{
		const TArray<FMeridianAudioLayerGain> Gains = Mixer.Evaluate(Time);
		const float GainA = FMath::Max(0.0f, GainOf(Gains, TEXT("A")));
		const float GainB = FMath::Max(0.0f, GainOf(Gains, TEXT("B")));
		bConstantPower &= FMath::IsNearlyEqual(GainA * GainA + GainB * GainB, 1.0f, 0.001f);
	}
	TestTrue(TEXT("equal-power crossfade: A^2 + B^2 stays 1 (no loudness dip)"), bConstantPower);

	FMeridianAudioSettings Settings;
	TestEqual(TEXT("default music = 0.8"), MeridianAudio::GetBusVolume(Settings, EMeridianAudioBus::Music), 0.8f, 0.001f);
	Settings.MasterVolume = 0.5f;
	TestEqual(TEXT("master scales categories"), MeridianAudio::GetBusVolume(Settings, EMeridianAudioBus::Music), 0.4f, 0.001f);
	Settings.DialogueVolume = 0.0f;
	TestEqual(TEXT("muted category"), MeridianAudio::GetBusVolume(Settings, EMeridianAudioBus::Dialogue), 0.0f);
	Settings.MasterVolume = 3.0f;
	Settings.CreatureVolume = -1.0f;
	TestEqual(TEXT("out-of-range master clamped"), MeridianAudio::GetBusVolume(Settings, EMeridianAudioBus::Sfx), 1.0f);
	TestEqual(TEXT("out-of-range category clamped"), MeridianAudio::GetBusVolume(Settings, EMeridianAudioBus::Creature), 0.0f);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
