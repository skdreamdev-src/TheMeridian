#include "Tests/MeridianSliceFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Dialogue/MeridianDialogueDefinition.h"
#include "Dialogue/MeridianDialogueTypes.h"
#include "Save/MeridianSaveCodec.h"

namespace MeridianDialogueTest
{
	using MeridianSlice::Line;
	using MeridianSlice::Choice;
	using MeridianSlice::MakeKeeperIntro;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianDialogueValidationTest, "Meridian.Dialogue.DefinitionValidation", MERIDIAN_TEST_FLAGS)
bool FMeridianDialogueValidationTest::RunTest(const FString& Parameters)
{
	using namespace MeridianTest;
	using namespace MeridianDialogueTest;
	ExpectResult(*this, TEXT("keeper intro valid"), MakeKeeperIntro()->Validate(), EMeridianReason::None);

	UMeridianDialogueDefinition* Broken = MakeKeeperIntro();
	Broken->Nodes[0].NextNodeId = TEXT("Missing");
	ExpectResult(*this, TEXT("dangling link"), Broken->Validate(), EMeridianReason::InvalidArgument);

	Broken = MakeKeeperIntro();
	Broken->Nodes.Add(Line(TEXT("Orphan"), TEXT("Nobody reaches this.")));
	ExpectResult(*this, TEXT("unreachable node"), Broken->Validate(), EMeridianReason::InvalidArgument);

	Broken = MakeKeeperIntro();
	for (FMeridianDialogueChoice& Each : Broken->Nodes[1].Choices)
	{
		Each.Conditions = Broken->Nodes[1].Choices[1].Conditions;
	}
	ExpectResult(*this, TEXT("no unconditional fallback choice (softlock risk)"), Broken->Validate(), EMeridianReason::InvalidArgument);

	Broken = MakeKeeperIntro();
	Broken->Nodes[1].NextNodeId = TEXT("GatesAnswer");
	ExpectResult(*this, TEXT("NextNodeId on a choice node"), Broken->Validate(), EMeridianReason::InvalidArgument);

	Broken = MakeKeeperIntro();
	Broken->Nodes[1].Choices[0].Consequences[0].Key = TEXT("KeeperFirstTopic");
	ExpectResult(*this, TEXT("flag without Choice. namespace"), Broken->Validate(), EMeridianReason::InvalidArgument);

	Broken = MakeKeeperIntro();
	Broken->Nodes[1].Choices[1].Conditions[0].Key = TEXT("Secret_Unlisted_Flag");
	ExpectResult(*this, TEXT("condition on undocumented world state"), Broken->Validate(), EMeridianReason::InvalidArgument);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianDialogueFlowTest, "Meridian.Dialogue.ChoicesRecordConsequences", MERIDIAN_TEST_FLAGS)
bool FMeridianDialogueFlowTest::RunTest(const FString& Parameters)
{
	using namespace MeridianTest;
	using namespace MeridianDialogueTest;
	const FMeridianWorldStateRegistry& Registry = FMeridianWorldStateRegistry::Project();
	const UMeridianDialogueDefinition* Dialogue = MakeKeeperIntro();
	FMeridianSaveData Profile = MeridianSave::MakeNewProfile(TEXT("DialogueTest"));
	FMeridianDialogueSession Session;

	ExpectResult(*this, TEXT("advance before start"), MeridianDialogue::Advance(Session, *Dialogue), EMeridianReason::DialogueNotRunning);
	ExpectResult(*this, TEXT("start"), MeridianDialogue::Start(Session, *Dialogue), EMeridianReason::None);
	TestEqual(TEXT("starts at greeting"), Session.CurrentNodeId, FName(TEXT("Greeting")));
	ExpectResult(*this, TEXT("advance"), MeridianDialogue::Advance(Session, *Dialogue), EMeridianReason::None);
	ExpectResult(*this, TEXT("cannot skip a choice"), MeridianDialogue::Advance(Session, *Dialogue), EMeridianReason::DialogueAwaitingChoice);

	TArray<FName> Choices = MeridianDialogue::GetAvailableChoices(Session, *Dialogue, Profile, Registry);
	TestTrue(TEXT("archive question hidden before the anchor is restored"), Choices == TArray<FName>{ TEXT("AskGates"), TEXT("Leave") });

	const FMeridianSaveData Before = Profile;
	ExpectResult(*this, TEXT("hidden choice rejected"), MeridianDialogue::Choose(Session, *Dialogue, TEXT("AskArchive"), Profile, Registry), EMeridianReason::DialogueChoiceUnavailable);
	ExpectResult(*this, TEXT("unknown choice rejected"), MeridianDialogue::Choose(Session, *Dialogue, TEXT("Dance"), Profile, Registry), EMeridianReason::DialogueChoiceUnavailable);
	TestTrue(TEXT("rejected choices changed nothing"), MeridianSave::AreEquivalent(Before, Profile));
	TestEqual(TEXT("still on the question"), Session.CurrentNodeId, FName(TEXT("Question")));

	ExpectResult(*this, TEXT("ask about gates"), MeridianDialogue::Choose(Session, *Dialogue, TEXT("AskGates"), Profile, Registry), EMeridianReason::None);
	const FName* Topic = Profile.Narrative.ChoiceFlags.Find(TEXT("Choice.W00.KeeperFirstTopic"));
	TestTrue(TEXT("choice flag recorded"), Topic && *Topic == FName(TEXT("Gates")));
	TestEqual(TEXT("relationship adjusted"), Profile.Narrative.RelationshipStates.FindRef(TEXT("Character.StationKeeper")), 1);
	TestEqual(TEXT("moved to answer"), Session.CurrentNodeId, FName(TEXT("GatesAnswer")));
	ExpectResult(*this, TEXT("finish"), MeridianDialogue::Advance(Session, *Dialogue), EMeridianReason::None);
	TestFalse(TEXT("conversation ended"), Session.bRunning);
	ExpectResult(*this, TEXT("profile valid with dialogue consequences"), MeridianSave::Validate(Profile), EMeridianReason::None);

	// After the Echoes Anchor is restored the archive question appears and records evidence.
	Profile.WorldProgress.WorldState.SetBool(Registry, TEXT("Anchor_Echoes_Restored"), true);
	MeridianDialogue::Start(Session, *Dialogue);
	MeridianDialogue::Advance(Session, *Dialogue);
	Choices = MeridianDialogue::GetAvailableChoices(Session, *Dialogue, Profile, Registry);
	TestTrue(TEXT("archive question offered"), Choices.Contains(FName(TEXT("AskArchive"))));
	ExpectResult(*this, TEXT("ask about archive"), MeridianDialogue::Choose(Session, *Dialogue, TEXT("AskArchive"), Profile, Registry), EMeridianReason::None);
	TestTrue(TEXT("evidence recorded"), Profile.Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W00.KeeperArchiveAccount"))));
	TestFalse(TEXT("ended (no next node)"), Session.bRunning);

	// Consequences are atomic: a failing consequence applies nothing and does not advance.
	UMeridianDialogueDefinition* Risky = MakeKeeperIntro();
	FMeridianDialogueConsequence BadState;
	BadState.Type = EMeridianDialogueConsequenceType::SetWorldState;
	BadState.StateEffect.Key = TEXT("Anchor_Echoes_Restored");
	Risky->Nodes[1].Choices[0].Consequences.Add(BadState);
	FMeridianWorldStateRegistry EmptyRegistry;
	FMeridianSaveData Fresh = MeridianSave::MakeNewProfile(TEXT("DialogueAtomic"));
	const FMeridianSaveData FreshBefore = Fresh;
	MeridianDialogue::Start(Session, *Risky);
	MeridianDialogue::Advance(Session, *Risky);
	ExpectResult(*this, TEXT("failing consequence"), MeridianDialogue::Choose(Session, *Risky, TEXT("AskGates"), Fresh, EmptyRegistry), EMeridianReason::UnregisteredStateKey);
	TestTrue(TEXT("no partial consequences"), MeridianSave::AreEquivalent(FreshBefore, Fresh));
	TestEqual(TEXT("did not advance"), Session.CurrentNodeId, FName(TEXT("Question")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianDialogueSubtitleTest, "Meridian.Dialogue.Subtitles", MERIDIAN_TEST_FLAGS)
bool FMeridianDialogueSubtitleTest::RunTest(const FString& Parameters)
{
	using namespace MeridianDialogueTest;
	const FMeridianDialogueNode Spoken = Line(TEXT("A"), TEXT("You made it through. Few do."));
	const FMeridianDialogueNode Narration = Line(TEXT("B"), TEXT("The gate hums."), nullptr, nullptr);

	FMeridianAccessibilitySettings Settings;
	FMeridianSubtitle Subtitle = MeridianDialogue::MakeSubtitle(Spoken, Settings);
	TestTrue(TEXT("visible by default"), Subtitle.bVisible);
	TestTrue(TEXT("speaker label by default"), Subtitle.bShowSpeakerLabel);
	TestFalse(TEXT("narration has no speaker label"), MeridianDialogue::MakeSubtitle(Narration, Settings).bShowSpeakerLabel);

	Settings.bSubtitlesEnabled = false;
	Settings.bSubtitleSpeakerLabels = false;
	Settings.SubtitleSize = EMeridianSubtitleSize::ExtraLarge;
	Subtitle = MeridianDialogue::MakeSubtitle(Spoken, Settings);
	TestFalse(TEXT("subtitles can be disabled"), Subtitle.bVisible);
	TestFalse(TEXT("speaker labels can be disabled"), Subtitle.bShowSpeakerLabel);
	TestTrue(TEXT("size setting carried"), Subtitle.Size == EMeridianSubtitleSize::ExtraLarge);

	TestEqual(TEXT("6 words -> 3.1 s"), MeridianDialogue::GetSubtitleSeconds(Spoken), 3.1f, 0.001f);
	TestEqual(TEXT("short lines get at least 2 s"), MeridianDialogue::GetSubtitleSeconds(Line(TEXT("C"), TEXT("Go."))), 2.0f);
	FString Long;
	for (int32 Index = 0; Index < 60; ++Index)
	{
		Long += TEXT("word ");
	}
	TestEqual(TEXT("long lines capped at 12 s"), MeridianDialogue::GetSubtitleSeconds(Line(TEXT("D"), *Long)), 12.0f);
	FMeridianDialogueNode Timed = Spoken;
	Timed.SubtitleSeconds = 5.5f;
	TestEqual(TEXT("authored time wins"), MeridianDialogue::GetSubtitleSeconds(Timed), 5.5f);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
