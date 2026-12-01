#include "Tests/MeridianTestHelpers.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Ecology/MeridianEcologyTypes.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianEcologyConfidenceTest, "Meridian.Ecology.ObservationsCarryConfidence", MERIDIAN_TEST_FLAGS)
bool FMeridianEcologyConfidenceTest::RunTest(const FString& Parameters)
{
	using namespace MeridianEcology;
	TestEqual(TEXT("nothing recorded: no confidence"), Confidence({}), 0.0f);
	TestEqual(TEXT("nothing recorded: no level"), Level(0.0f), EMeridianConfidence::None);

	const float Track = Confidence({ EMeridianSignKind::Track });
	TestEqual(TEXT("a single track is only possible"), Level(Track), EMeridianConfidence::Possible);
	TestTrue(TEXT("a sighting outweighs a track"), Confidence({ EMeridianSignKind::Sighting }) > Track);
	TestEqual(TEXT("track + call is probable"), Level(Confidence({ EMeridianSignKind::Track, EMeridianSignKind::Call })), EMeridianConfidence::Probable);
	TestEqual(TEXT("track + camera trap is probable, not yet confirmed"),
		Level(Confidence({ EMeridianSignKind::Track, EMeridianSignKind::CameraTrap })), EMeridianConfidence::Probable);
	TestEqual(TEXT("track + camera trap + call is confirmed"),
		Level(Confidence({ EMeridianSignKind::Track, EMeridianSignKind::CameraTrap, EMeridianSignKind::Call })), EMeridianConfidence::Confirmed);
	TestTrue(TEXT("never certain: even every sign stays below 1"), Confidence({ EMeridianSignKind::Track, EMeridianSignKind::Call, EMeridianSignKind::Feeding,
		EMeridianSignKind::CameraTrap, EMeridianSignKind::Sighting }) < 1.0f);

	// Journal round trip: signs are evidence IDs, so they persist with the save.
	const FName Lynx(TEXT("Lynx"));
	TArray<FName> Journal = { SignEvidenceId(Lynx, EMeridianSignKind::Track), SignEvidenceId(TEXT("RedDeer"), EMeridianSignKind::Sighting),
		TEXT("Evidence.W03.FloorPlan") };
	TSet<EMeridianSignKind> Signs;
	TestEqual(TEXT("only the lynx's own signs count"), ConfidenceFromJournal(Journal, Lynx, &Signs), Track);
	TestTrue(TEXT("the signs are reported"), Signs.Num() == 1 && Signs.Contains(EMeridianSignKind::Track));
	TestEqual(TEXT("evidence ID format"), SignEvidenceId(Lynx, EMeridianSignKind::CameraTrap), FName(TEXT("Evidence.W04.Sign.Lynx.CameraTrap")));

	const FString Wording = Describe(FText::FromString(TEXT("Lynx")), { EMeridianSignKind::Track, EMeridianSignKind::Call }).ToString();
	TestTrue(TEXT("wording keeps the uncertainty visible"), Wording.Contains(TEXT("probable")) && Wording.Contains(TEXT("track")) && Wording.Contains(TEXT("call")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianEcologyBehaviourTest, "Meridian.Ecology.WildlifeBehaviourSets", MERIDIAN_TEST_FLAGS)
bool FMeridianEcologyBehaviourTest::RunTest(const FString& Parameters)
{
	using namespace MeridianEcology;
	FMeridianWildlifeParams Params;
	Params.AwarenessRadius = 1500.0f;
	Params.ComfortRadius = 800.0f;
	Params.ReactSeconds = 1.5f;
	Params.SettleSeconds = 4.0f;
	auto Run = [&Params](FMeridianWildlifeAwareness& A, float Distance, float Seconds)
	{
		EMeridianWildlifeState State = A.State;
		for (int32 Frame = 0, Frames = FMath::RoundToInt(Seconds * 60.0f); Frame < Frames; ++Frame)
		{
			State = UpdateAwareness(A, Distance, 1.0f / 60.0f, Params);
		}
		return State;
	};

	FMeridianWildlifeAwareness A;
	TestEqual(TEXT("far away: calm"), Run(A, 3000.0f, 5.0f), EMeridianWildlifeState::Calm);
	TestEqual(TEXT("noticed at a distance: wary, not fleeing"), Run(A, 1200.0f, 10.0f), EMeridianWildlifeState::Wary);
	TestEqual(TEXT("no disturbance from watching at a respectful distance"), A.Disturbances, 0);
	TestEqual(TEXT("crowded briefly: still only wary"), Run(A, 600.0f, 1.0f), EMeridianWildlifeState::Wary);
	TestEqual(TEXT("stepping back resets the warning"), Run(A, 1200.0f, 0.5f), EMeridianWildlifeState::Wary);
	TestEqual(TEXT("crowded again for 1 s: still wary (the reset held)"), Run(A, 600.0f, 1.0f), EMeridianWildlifeState::Wary);
	TestEqual(TEXT("crowded past ReactSeconds: reacts"), Run(A, 600.0f, 0.6f), EMeridianWildlifeState::Reacting);
	TestEqual(TEXT("one disturbance recorded"), A.Disturbances, 1);
	TestEqual(TEXT("a reaction runs its course while the player stays near"), Run(A, 1200.0f, 6.0f), EMeridianWildlifeState::Reacting);
	TestEqual(TEXT("left alone, it settles"), Run(A, 3000.0f, 4.1f), EMeridianWildlifeState::Calm);
	TestEqual(TEXT("still one disturbance"), A.Disturbances, 1);
	TestEqual(TEXT("negative time counts as zero (noticing itself is instant)"), UpdateAwareness(A, 100.0f, -10.0f, Params), EMeridianWildlifeState::Wary);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianFieldStudyTest, "Meridian.Ecology.FieldStudySharesTheRules", MERIDIAN_TEST_FLAGS)
bool FMeridianFieldStudyTest::RunTest(const FString& Parameters)
{
	using namespace MeridianEcology;
	// Field Study (Primeval) and Field Ecology (Wild Earth) are one observation verb.
	TestTrue(TEXT("Field Ecology observes"), IsObservationAbility(MeridianTags::Ability_FieldEcology));
	TestTrue(TEXT("Field Study observes"), IsObservationAbility(MeridianTags::Ability_FieldStudy));
	TestFalse(TEXT("Echo Pulse does not"), IsObservationAbility(MeridianTags::Ability_EchoPulse));
	// Signs are filed under the world they were recorded in; Wild Earth's IDs are unchanged.
	TestEqual(TEXT("world segment of Primeval"), WorldSegment(MeridianTags::World_W08_Primeval), FString(TEXT("W08")));
	TestEqual(TEXT("not a world: Wild Earth's default"), WorldSegment(MeridianTags::Ability_FieldStudy), FString(TEXT("W04")));
	TestEqual(TEXT("Primeval sign ID"), SignEvidenceId(TEXT("Triceratops"), EMeridianSignKind::Call, TEXT("W08")), FName(TEXT("Evidence.W08.Sign.Triceratops.Call")));
	TestEqual(TEXT("Wild Earth sign ID unchanged"), SignEvidenceId(TEXT("Lynx"), EMeridianSignKind::Track), FName(TEXT("Evidence.W04.Sign.Lynx.Track")));
	// Confidence reads signs wherever they were recorded: track + feeding + call is probable (the first dossier).
	const TArray<FName> Journal = { SignEvidenceId(TEXT("Triceratops"), EMeridianSignKind::Track, TEXT("W08")),
		SignEvidenceId(TEXT("Triceratops"), EMeridianSignKind::Feeding, TEXT("W08")), SignEvidenceId(TEXT("Triceratops"), EMeridianSignKind::Call, TEXT("W08")),
		SignEvidenceId(TEXT("Lynx"), EMeridianSignKind::Sighting) };
	TSet<EMeridianSignKind> Signs;
	const float Trike = ConfidenceFromJournal(Journal, TEXT("Triceratops"), &Signs);
	TestEqual(TEXT("three kinds of Primeval sign found"), Signs.Num(), 3);
	TestEqual(TEXT("track + feeding + call: probable, not confirmed"), Level(Trike), EMeridianConfidence::Probable);
	TestEqual(TEXT("other species' signs do not count"), Level(ConfidenceFromJournal(Journal, TEXT("Tyrannosaurus"))), EMeridianConfidence::None);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
