#include "Tests/MeridianSliceFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Core/MeridianContentCatalog.h"

namespace MeridianContentTest
{
	bool AnyContains(const TArray<FString>& Messages, const TCHAR* Needle)
	{
		return Messages.ContainsByPredicate([Needle](const FString& Message) { return Message.Contains(Needle); });
	}

	void DumpReport(FAutomationTestBase& Test, const FMeridianContentReport& Report)
	{
		for (const FString& Error : Report.Errors)
		{
			Test.AddInfo(TEXT("content error: ") + Error);
		}
		for (const FString& Warning : Report.Warnings)
		{
			Test.AddInfo(TEXT("content warning: ") + Warning);
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianContentSliceTest, "Meridian.Content.EchoesSliceIsConsistent", MERIDIAN_TEST_FLAGS)
bool FMeridianContentSliceTest::RunTest(const FString& Parameters)
{
	using namespace MeridianContentTest;
	const FMeridianSliceFixture Slice;
	const FMeridianContentReport Report = MeridianContent::ValidateCatalog(Slice.MakeCatalog());
	DumpReport(*this, Report);

	TestEqual(TEXT("slice has no content errors"), Report.Errors.Num(), 0);
	// The only expected gap: the next chapter's locked gate (Primeval) has no audio state yet; its sounds come with chapter 8.
	TestEqual(TEXT("exactly one warning"), Report.Warnings.Num(), 1);
	TestTrue(TEXT("warning is the silent W08"), AnyContains(Report.Warnings, TEXT("[World.W08.Primeval] has no audio state")));
	TestTrue(TEXT("Dreamwalker has its world audio"), Slice.DreamwalkerAudio && Slice.DreamwalkerAudio->bWorldDefault);
	TestTrue(TEXT("the Last Train has its world audio"), Slice.LastTrainAudio && Slice.LastTrainAudio->bWorldDefault);
	TestTrue(TEXT("Deep Blue: dock default, underwater variant"), Slice.DeepBlueAudio && Slice.DeepBlueAudio->bWorldDefault && Slice.UnderwaterAudio && !Slice.UnderwaterAudio->bWorldDefault);
	TestTrue(TEXT("Wild Earth has its world audio"), Slice.WildEarthAudio && Slice.WildEarthAudio->bWorldDefault);
	TestTrue(TEXT("the House has its world audio"), Slice.HouseAudio && Slice.HouseAudio->bWorldDefault && Slice.HousePressureAudio && !Slice.HousePressureAudio->bWorldDefault);
	TestTrue(TEXT("Last Signal has its world audio"), Slice.LastSignalAudio && Slice.LastSignalAudio->bWorldDefault);
	TestTrue(TEXT("its alert variant is not a world default"), Slice.LastSignalAlertAudio && !Slice.LastSignalAlertAudio->bWorldDefault);

	// A dangling alert variant is an error (the alert would silently do nothing).
	FMeridianContentCatalog Broken = Slice.MakeCatalog();
	Broken.AudioStates.Remove(Slice.LastSignalAlertAudio);
	const FMeridianContentReport BrokenReport = MeridianContent::ValidateCatalog(Broken);
	TestTrue(TEXT("missing alert variant reported"), AnyContains(BrokenReport.Errors, TEXT("alert variant Audio.W02.Alert does not exist")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianContentRulesTest, "Meridian.Content.CrossReferenceRules", MERIDIAN_TEST_FLAGS)
bool FMeridianContentRulesTest::RunTest(const FString& Parameters)
{
	using namespace MeridianContentTest;

	// Reward item not registered with the Asset Manager.
	{
		FMeridianSliceFixture Slice;
		FMeridianContentCatalog Catalog = Slice.MakeCatalog();
		Catalog.Items.Remove(Slice.SurveyNotes);
		const FMeridianContentReport Report = MeridianContent::ValidateCatalog(Catalog);
		TestTrue(TEXT("unregistered reward item is an error"), AnyContains(Report.Errors, TEXT("Item.SurveyNotes.W01")));
	}

	// Missing prerequisite.
	{
		FMeridianSliceFixture Slice;
		Slice.FloodedArchive->PrerequisiteQuestIds = { TEXT("Quest.W01.DoesNotExist") };
		const FMeridianContentReport Report = MeridianContent::ValidateCatalog(Slice.MakeCatalog());
		TestTrue(TEXT("missing prerequisite is an error"), AnyContains(Report.Errors, TEXT("Quest.W01.DoesNotExist")));
	}

	// Prerequisite cycle: the prologue now requires the chapter finale.
	{
		FMeridianSliceFixture Slice;
		Slice.StationBetween->PrerequisiteQuestIds = { Slice.ReturnToMeridian->QuestId };
		const FMeridianContentReport Report = MeridianContent::ValidateCatalog(Slice.MakeCatalog());
		TestTrue(TEXT("cycle is an error"), AnyContains(Report.Errors, TEXT("prerequisite cycle")));
	}

	// Main quest in chapter 1 depending on a chapter 2 quest.
	{
		FMeridianSliceFixture Slice;
		UMeridianQuestDefinition* Later = Slice.Keep(MeridianSlice::MakeQuestDef(TEXT("Quest.W02.DistrictWithoutAName"), MeridianTags::World_W02_LastSignal,
			EMeridianQuestCategory::Main, {}, { MeridianSlice::Stage(TEXT("Enter"), { MeridianTest::Objective(TEXT("EnterDistrict")) }) }));
		Slice.FloodedArchive->PrerequisiteQuestIds.Add(Later->QuestId);
		FMeridianContentCatalog Catalog = Slice.MakeCatalog();
		Catalog.Quests.Add(Later);
		const FMeridianContentReport Report = MeridianContent::ValidateCatalog(Catalog);
		TestTrue(TEXT("chapter inversion is an error"), AnyContains(Report.Errors, TEXT("from later chapter 2")));
		TestFalse(TEXT("W02 definition present: no missing-world warning"), AnyContains(Report.Warnings, TEXT("unlocks World.W02.LastSignal")));
	}

	// Optional content may depend on the chapter finale (only main quests are order-checked).
	{
		FMeridianSliceFixture Slice;
		Slice.MissingSurveyNotes->PrerequisiteQuestIds.Add(Slice.ReturnToMeridian->QuestId);
		const FMeridianContentReport Report = MeridianContent::ValidateCatalog(Slice.MakeCatalog());
		TestEqual(TEXT("side quest ordering is allowed"), Report.Errors.Num(), 0);
	}

	// Duplicate stable IDs across assets.
	{
		FMeridianSliceFixture Slice;
		UMeridianItemDefinition* Copy = Slice.Keep(MeridianSlice::MakeItemDef(TEXT("Item.AnchorFragment.W01"), EMeridianItemCategory::KeyCredential, 1));
		FMeridianContentCatalog Catalog = Slice.MakeCatalog();
		Catalog.Items.Add(Copy);
		const FMeridianContentReport Report = MeridianContent::ValidateCatalog(Catalog);
		TestTrue(TEXT("duplicate item ID is an error"), AnyContains(Report.Errors, TEXT("is used by both")));
	}

	// Dialogue references: missing quest is an error, unobtainable evidence is a warning.
	{
		FMeridianSliceFixture Slice;
		FMeridianDialogueCondition QuestDone;
		QuestDone.Type = EMeridianDialogueConditionType::QuestStateIs;
		QuestDone.Key = TEXT("Quest.W01.Imaginary");
		FMeridianDialogueCondition HasClue;
		HasClue.Type = EMeridianDialogueConditionType::HasEvidence;
		HasClue.Key = TEXT("Evidence.W01.NeverGranted");
		Slice.KeeperIntro->Nodes[1].Choices[1].Conditions = { QuestDone, HasClue };
		const FMeridianContentReport Report = MeridianContent::ValidateCatalog(Slice.MakeCatalog());
		TestTrue(TEXT("dialogue -> missing quest is an error"), AnyContains(Report.Errors, TEXT("Quest.W01.Imaginary")));
		TestTrue(TEXT("dialogue -> unobtainable evidence is a warning"), AnyContains(Report.Warnings, TEXT("Evidence.W01.NeverGranted")));
	}

	// Coverage: a world nobody can unlock, and a world without audio.
	{
		FMeridianSliceFixture Slice;
		Slice.ConvergenceInterface->UnlockWorldIds.RemoveTag(MeridianTags::World_W08_Primeval); // now no quest unlocks W08
		FMeridianContentCatalog Catalog = Slice.MakeCatalog();
		Catalog.AudioStates.Remove(Slice.EchoesAudio);
		const FMeridianContentReport Report = MeridianContent::ValidateCatalog(Catalog);
		TestTrue(TEXT("unreachable world warned"), AnyContains(Report.Warnings, TEXT("[World.W08.Primeval] no quest unlocks")));
		TestTrue(TEXT("silent world warned"), AnyContains(Report.Warnings, TEXT("[World.W01.Echoes] has no audio state")));
	}

	// Invalid individual definitions surface through the catalog too.
	{
		FMeridianSliceFixture Slice;
		Slice.MemoryVision->UsableInWorlds.Reset();
		const FMeridianContentReport Report = MeridianContent::ValidateCatalog(Slice.MakeCatalog());
		TestTrue(TEXT("definition Validate() errors included"), AnyContains(Report.Errors, TEXT("UsableInWorlds must include HomeWorldId")));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianContentProjectTest, "Meridian.Content.ProjectAssets", MERIDIAN_TEST_FLAGS)
bool FMeridianContentProjectTest::RunTest(const FString& Parameters)
{
	using namespace MeridianContentTest;
	TArray<UObject*> Loaded;
	TArray<FString> LoadErrors;
	const FMeridianContentCatalog Catalog = MeridianContent::LoadProjectCatalog(Loaded, LoadErrors);
	TArray<TStrongObjectPtr<UObject>> KeepAlive;
	for (UObject* Object : Loaded)
	{
		KeepAlive.Emplace(Object);
	}

	for (const FString& Error : LoadErrors)
	{
		AddError(TEXT("load: ") + Error);
	}
	AddInfo(FString::Printf(TEXT("Project content: %d world(s), %d quest(s), %d item(s), %d ability(ies), %d dialogue(s), %d audio state(s)"),
		Catalog.Worlds.Num(), Catalog.Quests.Num(), Catalog.Items.Num(), Catalog.Abilities.Num(), Catalog.Dialogues.Num(), Catalog.AudioStates.Num()));

	const FMeridianContentReport Report = MeridianContent::ValidateCatalog(Catalog);
	for (const FString& Error : Report.Errors)
	{
		AddError(Error);
	}
	for (const FString& Warning : Report.Warnings)
	{
		AddWarning(Warning);
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
