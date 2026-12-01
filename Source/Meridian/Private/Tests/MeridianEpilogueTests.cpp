#include "Tests/MeridianTestHelpers.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Dialogue/MeridianDialogueDefinition.h"
#include "Dialogue/MeridianDialogueTypes.h"
#include "Game/MeridianEpilogue.h"
#include "Save/MeridianSaveCodec.h"
#include "Save/MeridianSaveTypes.h"
#include "World/MeridianWorldStateTypes.h"

namespace MeridianEpilogueTest
{
	bool AnyLineContains(const TArray<FText>& Lines, const TCHAR* Fragment)
	{
		return Lines.ContainsByPredicate([Fragment](const FText& Line) { return Line.ToString().Contains(Fragment); });
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianEpilogueTest, "Meridian.Finale.EpilogueReflectsTheWorldState", MERIDIAN_TEST_FLAGS)
bool FMeridianEpilogueTest::RunTest(const FString& Parameters)
{
	using namespace MeridianEpilogueTest;
	const FMeridianWorldStateRegistry& Registry = FMeridianWorldStateRegistry::Project();
	FMeridianSaveData Profile = MeridianSave::MakeNewProfile(TEXT("EpilogueTest"));

	TestEqual(TEXT("undecided: no epilogue yet"), MeridianEpilogue::Compose(Profile).Num(), 0);

	// Each ending family opens differently, and none is missing.
	TSet<FString> Openings;
	for (const FName Family : MeridianEpilogue::EndingFamilies())
	{
		TestTrue(*FString::Printf(TEXT("%s is a valid Convergence_Choice"), *Family.ToString()), Profile.WorldProgress.WorldState.SetEnum(Registry, TEXT("Convergence_Choice"), Family).IsOk());
		const TArray<FText> Lines = MeridianEpilogue::Compose(Profile);
		TestTrue(*FString::Printf(TEXT("%s: an opening, a passengers line and a closing line at least"), *Family.ToString()), Lines.Num() >= 3);
		if (Lines.Num() > 0)
		{
			Openings.Add(Lines[0].ToString());
		}
	}
	TestEqual(TEXT("three distinct openings"), Openings.Num(), 3);

	// A fresh save only shows what every run has; what the player changed adds lines.
	Profile.WorldProgress.WorldState.SetEnum(Registry, TEXT("Convergence_Choice"), TEXT("SharedThreshold"));
	TArray<FText> Lines = MeridianEpilogue::Compose(Profile);
	TestFalse(TEXT("no nest line without the basin choice"), AnyLineContains(Lines, TEXT("cordon")));
	TestTrue(TEXT("default trust: passengers keep to themselves"), AnyLineContains(Lines, TEXT("keep to themselves")));
	Profile.WorldProgress.WorldState.SetInt(Registry, TEXT("Train_Crew_Trust"), 6);
	Profile.WorldProgress.WorldState.SetEnum(Registry, TEXT("WildEarth_Corridor_Status"), TEXT("Restored"));
	Profile.Narrative.ChoiceFlags.Add(TEXT("Choice.W07.Reflection"), TEXT("Kept"));
	Profile.Narrative.ChoiceFlags.Add(TEXT("Choice.W08.BasinPriority"), TEXT("Nests"));
	Profile.Journal.EvidenceIds.Add(TEXT("Evidence.W08.FirstFracture"));
	Lines = MeridianEpilogue::Compose(Profile);
	TestTrue(TEXT("trust earned: a crew"), AnyLineContains(Lines, TEXT("as a crew")));
	TestTrue(TEXT("the corridor stays open"), AnyLineContains(Lines, TEXT("migration corridor stays open")));
	TestTrue(TEXT("the kept reflection"), AnyLineContains(Lines, TEXT("keeps a door open")));
	TestTrue(TEXT("the nests behind the cordon"), AnyLineContains(Lines, TEXT("behind the cordon")));
	TestTrue(TEXT("the oldest fracture"), AnyLineContains(Lines, TEXT("older than anyone's experiment")));
	Profile.Narrative.ChoiceFlags.Add(TEXT("Choice.W08.BasinPriority"), TEXT("Station"));
	TestTrue(TEXT("a different basin choice, a different line"), AnyLineContains(MeridianEpilogue::Compose(Profile), TEXT("on the ridge")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianEnumConditionTest, "Meridian.Finale.EnumWorldStateConditions", MERIDIAN_TEST_FLAGS)
bool FMeridianEnumConditionTest::RunTest(const FString& Parameters)
{
	const FMeridianWorldStateRegistry& Registry = FMeridianWorldStateRegistry::Project();
	FMeridianSaveData Profile = MeridianSave::MakeNewProfile(TEXT("ConditionTest"));
	FMeridianDialogueCondition Mastered;
	Mastered.Type = EMeridianDialogueConditionType::WorldStateEnumIs;
	Mastered.Key = TEXT("Dreamwalker_RuleMastery");
	Mastered.FlagValue = TEXT("Mastered");
	TestFalse(TEXT("unproven at first: the Convergence table stays shut"), MeridianDialogue::EvaluateCondition(Mastered, Profile, Registry));
	Profile.WorldProgress.WorldState.SetEnum(Registry, TEXT("Dreamwalker_RuleMastery"), TEXT("Mastered"));
	TestTrue(TEXT("mastered after 7.4: it opens"), MeridianDialogue::EvaluateCondition(Mastered, Profile, Registry));

	FMeridianDialogueCondition Decided;
	Decided.Type = EMeridianDialogueConditionType::WorldStateEnumIs;
	Decided.Key = TEXT("Convergence_Choice");
	Decided.FlagValue = TEXT("Undecided");
	Decided.bNegate = true;
	TestFalse(TEXT("nothing to commit while undecided"), MeridianDialogue::EvaluateCondition(Decided, Profile, Registry));
	Profile.WorldProgress.WorldState.SetEnum(Registry, TEXT("Convergence_Choice"), TEXT("SeparatePaths"));
	TestTrue(TEXT("a decision can be committed"), MeridianDialogue::EvaluateCondition(Decided, Profile, Registry));
	TestFalse(TEXT("an undocumented value is rejected by the store"),
		Profile.WorldProgress.WorldState.SetEnum(Registry, TEXT("Convergence_Choice"), TEXT("Everything")).IsOk());
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
