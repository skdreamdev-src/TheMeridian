#include "Tests/MeridianSliceFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Dialogue/MeridianDialogueDefinition.h"
#include "Dialogue/MeridianDialogueTypes.h"
#include "Game/MeridianEpilogue.h"
#include "Save/MeridianSaveCodec.h"
#include "World/MeridianWorldStateTypes.h"

/**
 * Chapter outcomes (decision 0016): the Echoes archive choice, Last Signal's district power and the House's
 * memory thread. Each is a recorded choice flag, every answer completes its chapter, and each value shows up
 * later: in the Keeper's lines, in the epilogue, and (in the maps) as room states and revisit lines.
 */
namespace MeridianOutcomeTest
{
	/** Starts Dialogue, advances to its first choice node and returns the choices offered there. */
	TArray<FName> OpenQuestion(FMeridianDialogueSession& Session, const UMeridianDialogueDefinition& Dialogue, const FMeridianSaveData& Profile)
	{
		const FMeridianWorldStateRegistry& Registry = FMeridianWorldStateRegistry::Project();
		MeridianDialogue::Start(Session, Dialogue);
		for (int32 Guard = 0; Guard < 8 && Session.bRunning; ++Guard)
		{
			const TArray<FName> Choices = MeridianDialogue::GetAvailableChoices(Session, Dialogue, Profile, Registry);
			if (Choices.Num() > 0)
			{
				return Choices;
			}
			MeridianDialogue::Advance(Session, Dialogue);
		}
		return {};
	}

	bool AnyLineContains(const TArray<FText>& Lines, const TCHAR* Fragment)
	{
		return Lines.ContainsByPredicate([Fragment](const FText& Line) { return Line.ToString().Contains(Fragment); });
	}

	struct FOutcome
	{
		const TCHAR* ChoiceId;
		const TCHAR* Value;
		const TCHAR* EpilogueFragment;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianChapterOutcomesTest, "Meridian.Outcomes.ChapterChoices", MERIDIAN_TEST_FLAGS)
bool FMeridianChapterOutcomesTest::RunTest(const FString& Parameters)
{
	using namespace MeridianTest;
	using namespace MeridianOutcomeTest;
	const FMeridianWorldStateRegistry& Registry = FMeridianWorldStateRegistry::Project();
	FMeridianSliceFixture Slice;

	struct FCase
	{
		const UMeridianDialogueDefinition* Dialogue;
		const TCHAR* FlagKey;
		TArray<FOutcome> Outcomes;
	};
	const TArray<FCase> Cases = {
		{ Slice.ArchiveChoice, TEXT("Choice.W01.ArchivePriority"), {
			{ TEXT("PreserveArchive"), TEXT("Preserved"), TEXT("sealed vaults stay dry") },
			{ TEXT("ExtractArtifact"), TEXT("Extracted"), TEXT("star plate") },
			{ TEXT("StabilizeChamber"), TEXT("Stabilized"), TEXT("flooded chamber holds") } } },
		{ Slice.DistrictPower, TEXT("Choice.W02.DistrictPower"), {
			{ TEXT("PowerDistrict"), TEXT("Survivors"), TEXT("lamps still hang") },
			{ TEXT("RerouteToGate"), TEXT("Gate"), TEXT("stayed dark so the Meridian's gate could hold") } } },
		{ Slice.MemoryThread, TEXT("Choice.W03.MemoryThread"), {
			{ TEXT("PreserveMemory"), TEXT("Preserved"), TEXT("keeps its last memory") },
			{ TEXT("ReleaseOccupant"), TEXT("Released"), TEXT("lets its last memory rest") } } } };

	for (const FCase& Case : Cases)
	{
		if (!TestNotNull(TEXT("outcome dialogue built"), Case.Dialogue))
		{
			continue;
		}
		const FString Id = Case.Dialogue->DialogueId.ToString();
		TestTrue(*FString::Printf(TEXT("%s validates"), *Id), Case.Dialogue->Validate().IsOk());
		TArray<FName> Expected;
		for (const FOutcome& Outcome : Case.Outcomes) { Expected.Add(Outcome.ChoiceId); }
		{
			FMeridianDialogueSession Session;
			const FMeridianSaveData Fresh = MeridianSave::MakeNewProfile(TEXT("OutcomeTest"));
			TestTrue(*FString::Printf(TEXT("%s offers every outcome, with no way to skip it"), *Id), OpenQuestion(Session, *Case.Dialogue, Fresh) == Expected);
		}
		TSet<FString> EpilogueLines;
		for (const FOutcome& Outcome : Case.Outcomes)
		{
			FMeridianSaveData Profile = MeridianSave::MakeNewProfile(TEXT("OutcomeTest"));
			FMeridianDialogueSession Session;
			OpenQuestion(Session, *Case.Dialogue, Profile);
			ExpectResult(*this, *FString::Printf(TEXT("%s: choose %s"), *Id, Outcome.ChoiceId),
				MeridianDialogue::Choose(Session, *Case.Dialogue, Outcome.ChoiceId, Profile, Registry), EMeridianReason::None);
			const FName* Recorded = Profile.Narrative.ChoiceFlags.Find(Case.FlagKey);
			TestTrue(*FString::Printf(TEXT("%s: %s = %s recorded"), *Id, Case.FlagKey, Outcome.Value), Recorded && *Recorded == FName(Outcome.Value));
			TestTrue(*FString::Printf(TEXT("%s: the answer follows"), *Id), Session.bRunning && MeridianDialogue::GetAvailableChoices(Session, *Case.Dialogue, Profile, Registry).Num() == 0);
			MeridianDialogue::Advance(Session, *Case.Dialogue);
			TestFalse(*FString::Printf(TEXT("%s: then the conversation ends"), *Id), Session.bRunning);
			ExpectResult(*this, TEXT("the profile stays valid"), MeridianSave::Validate(Profile), EMeridianReason::None);

			// The epilogue names this outcome, and only this one.
			Profile.WorldProgress.WorldState.SetEnum(Registry, TEXT("Convergence_Choice"), TEXT("SeparatePaths"));
			Profile.WorldProgress.WorldState.SetEnum(Registry, TEXT("House_MemoryThread_Resolved"), TEXT("Resolved"));
			const TArray<FText> Lines = MeridianEpilogue::Compose(Profile);
			TestTrue(*FString::Printf(TEXT("%s: epilogue mentions '%s'"), Outcome.Value, Outcome.EpilogueFragment), AnyLineContains(Lines, Outcome.EpilogueFragment));
			for (const FOutcome& Other : Case.Outcomes)
			{
				if (FCString::Strcmp(Other.Value, Outcome.Value) != 0 && FCString::Strcmp(Case.FlagKey, TEXT("Choice.W03.MemoryThread")) != 0)
				{
					TestFalse(*FString::Printf(TEXT("%s: no '%s' line"), Outcome.Value, Other.EpilogueFragment), AnyLineContains(Lines, Other.EpilogueFragment));
				}
			}
			FString Joined;
			for (const FText& Line : Lines) { Joined += Line.ToString() + TEXT("|"); }
			EpilogueLines.Add(Joined);
		}
		TestEqual(*FString::Printf(TEXT("%s: each outcome gives a different epilogue"), *Id), EpilogueLines.Num(), Case.Outcomes.Num());
	}

	// No outcome recorded (a save from before the choice existed): no outcome lines, and a resolved House still rests.
	{
		FMeridianSaveData Profile = MeridianSave::MakeNewProfile(TEXT("OutcomeTest"));
		Profile.WorldProgress.WorldState.SetEnum(Registry, TEXT("Convergence_Choice"), TEXT("UnifiedControl"));
		Profile.WorldProgress.WorldState.SetEnum(Registry, TEXT("House_MemoryThread_Resolved"), TEXT("Resolved"));
		const TArray<FText> Lines = MeridianEpilogue::Compose(Profile);
		TestFalse(TEXT("no archive line without the choice"), AnyLineContains(Lines, TEXT("star plate")) || AnyLineContains(Lines, TEXT("sealed vaults")) || AnyLineContains(Lines, TEXT("chamber holds")));
		TestFalse(TEXT("no district line without the choice"), AnyLineContains(Lines, TEXT("lamps still hang")) || AnyLineContains(Lines, TEXT("stayed dark")));
		TestTrue(TEXT("a resolved House without the choice keeps the original line"), AnyLineContains(Lines, TEXT("lets its last memory rest")));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianKeeperRemembersTest, "Meridian.Outcomes.KeeperRemembers", MERIDIAN_TEST_FLAGS)
bool FMeridianKeeperRemembersTest::RunTest(const FString& Parameters)
{
	using namespace MeridianTest;
	using namespace MeridianOutcomeTest;
	const FMeridianWorldStateRegistry& Registry = FMeridianWorldStateRegistry::Project();
	FMeridianSliceFixture Slice;
	const UMeridianDialogueDefinition& Keeper = *Slice.KeeperIntro;
	TestTrue(TEXT("the Keeper's dialogue validates"), Keeper.Validate().IsOk());

	FMeridianSaveData Profile = MeridianSave::MakeNewProfile(TEXT("KeeperTest"));
	FMeridianDialogueSession Session;
	TestTrue(TEXT("before chapter 1: only the gates"), OpenQuestion(Session, Keeper, Profile) == TArray<FName>({ TEXT("AskGates"), TEXT("Leave") }));

	Profile.WorldProgress.WorldState.SetBool(Registry, TEXT("Anchor_Echoes_Restored"), true);
	TArray<FName> Choices = OpenQuestion(Session, Keeper, Profile);
	TestTrue(TEXT("restored without a recorded choice: the plain archive topic"), Choices.Contains(FName(TEXT("AskArchive"))) && !Choices.Contains(FName(TEXT("AskArchiveExtracted"))));

	const TPair<const TCHAR*, const TCHAR*> Archive[] = { { TEXT("Preserved"), TEXT("ArchivePreservedAnswer") }, { TEXT("Extracted"), TEXT("ArchiveExtractedAnswer") },
		{ TEXT("Stabilized"), TEXT("ArchiveStabilizedAnswer") } };
	for (const TPair<const TCHAR*, const TCHAR*>& Entry : Archive)
	{
		FMeridianSaveData Chosen = Profile;
		Chosen.Narrative.ChoiceFlags.Add(TEXT("Choice.W01.ArchivePriority"), Entry.Key);
		Choices = OpenQuestion(Session, Keeper, Chosen);
		const FName Topic(FString(TEXT("AskArchive")) + Entry.Key);
		int32 ArchiveTopics = 0;
		for (const FName& Choice : Choices) { ArchiveTopics += Choice.ToString().StartsWith(TEXT("AskArchive")) ? 1 : 0; }
		TestTrue(*FString::Printf(TEXT("%s: exactly one archive topic, the matching one"), Entry.Key), Choices.Contains(Topic) && ArchiveTopics == 1);
		ExpectResult(*this, TEXT("ask about the archive"), MeridianDialogue::Choose(Session, Keeper, Topic, Chosen, Registry), EMeridianReason::None);
		TestEqual(*FString::Printf(TEXT("%s: the Keeper's own answer"), Entry.Key), Session.CurrentNodeId, FName(Entry.Value));
		TestTrue(TEXT("the archive account is still recorded"), Chosen.Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W00.KeeperArchiveAccount"))));
	}

	// The House topic appears only after chapter 3, and follows the memory-thread outcome.
	FMeridianSaveData House = Profile;
	House.Narrative.ChoiceFlags.Add(TEXT("Choice.W03.MemoryThread"), TEXT("Released"));
	TestFalse(TEXT("no House topic before the chapter is done"), OpenQuestion(Session, Keeper, House).Contains(FName(TEXT("AskHouseReleased"))));
	House.WorldProgress.QuestLog.Quests.FindOrAdd(TEXT("Quest.W03.PlanBeneathThePlan")).State = EMeridianQuestState::Completed;
	Choices = OpenQuestion(Session, Keeper, House);
	TestTrue(TEXT("released: the Keeper's released topic only"), Choices.Contains(FName(TEXT("AskHouseReleased"))) && !Choices.Contains(FName(TEXT("AskHousePreserved"))));
	ExpectResult(*this, TEXT("ask about the House"), MeridianDialogue::Choose(Session, Keeper, TEXT("AskHouseReleased"), House, Registry), EMeridianReason::None);
	TestEqual(TEXT("the released answer"), Session.CurrentNodeId, FName(TEXT("HouseReleasedAnswer")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianIntConditionTest, "Meridian.Outcomes.TrustConditions", MERIDIAN_TEST_FLAGS)
bool FMeridianIntConditionTest::RunTest(const FString& Parameters)
{
	const FMeridianWorldStateRegistry& Registry = FMeridianWorldStateRegistry::Project();
	FMeridianSaveData Profile = MeridianSave::MakeNewProfile(TEXT("TrustTest"));
	FMeridianDialogueCondition Trusted;
	Trusted.Type = EMeridianDialogueConditionType::WorldStateIntAtLeast;
	Trusted.Key = TEXT("Train_Crew_Trust");
	Trusted.IntValue = 6;
	FMeridianDialogueCondition Distant = Trusted;
	Distant.bNegate = true;
	TestFalse(TEXT("default trust (3) is not enough for the crew's support"), MeridianDialogue::EvaluateCondition(Trusted, Profile, Registry));
	TestTrue(TEXT("default trust: the quiet lines"), MeridianDialogue::EvaluateCondition(Distant, Profile, Registry));
	Profile.WorldProgress.WorldState.SetInt(Registry, TEXT("Train_Crew_Trust"), 5);
	TestFalse(TEXT("5 is still below 6"), MeridianDialogue::EvaluateCondition(Trusted, Profile, Registry));
	Profile.WorldProgress.WorldState.SetInt(Registry, TEXT("Train_Crew_Trust"), 6);
	TestTrue(TEXT("6 earns it"), MeridianDialogue::EvaluateCondition(Trusted, Profile, Registry));
	TestFalse(TEXT("and the quiet lines stop"), MeridianDialogue::EvaluateCondition(Distant, Profile, Registry));
	Profile.WorldProgress.WorldState.SetInt(Registry, TEXT("Train_Crew_Trust"), 10);
	TestTrue(TEXT("10 is at least 6"), MeridianDialogue::EvaluateCondition(Trusted, Profile, Registry));

	// Only a registered int key is a valid target for the condition.
	UMeridianDialogueDefinition* Dialogue = MeridianSlice::MakeKeeperIntro();
	Dialogue->Nodes[1].Choices[0].Conditions = { Trusted };
	TestTrue(TEXT("an int key validates"), Dialogue->Validate().IsOk());
	FMeridianDialogueCondition WrongType = Trusted;
	WrongType.Key = TEXT("Anchor_Echoes_Restored");
	Dialogue->Nodes[1].Choices[0].Conditions = { WrongType };
	TestFalse(TEXT("a bool key does not"), Dialogue->Validate().IsOk());
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
