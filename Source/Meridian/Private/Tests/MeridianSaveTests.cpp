#include "Tests/MeridianTestHelpers.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Inventory/MeridianInventoryTypes.h"
#include "Quest/MeridianQuestTypes.h"
#include "Save/MeridianSaveCodec.h"
#include "Save/MeridianSaveSubsystem.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	/** A profile exercising every persisted section with non-default values. */
	FMeridianSaveData MakeRichProfile(FAutomationTestBase& Test, const TCHAR* ProfileId)
	{
		using namespace MeridianTest;
		FMeridianSaveData Data = MeridianSave::MakeNewProfile(ProfileId);

		Data.Player.CurrentWorldId = MeridianTags::World_W01_Echoes;
		Data.Player.ArrivalPointId = MeridianTags::Arrival_W01_CanopyApproach;
		Data.Player.UnlockedAbilities.AddTag(MeridianTags::Ability_MemoryVision);
		Data.Player.HealthFraction = 0.75f;
		Data.Player.EquipmentSlots.Add(TEXT("Tool"), TEXT("Item.Tool.ArchaeologyKit"));
		MeridianInventory::Add(Data.Player.Inventory.Carried, TEXT("Item.AnchorFragment.W01"), 1, 1);
		MeridianInventory::Add(Data.Player.Inventory.Stored, TEXT("Item.ResearchNotes.W01"), 7, 0);

		ExpectResult(Test, TEXT("set world state"),
			Data.WorldProgress.WorldState.SetBool(FMeridianWorldStateRegistry::Project(), TEXT("Anchor_Echoes_Restored"), true), EMeridianReason::None);
		Data.WorldProgress.DiscoveredPointIds.Add(TEXT("Point.W01.OuterTerrace"));
		Data.WorldProgress.TrackedQuestId = TEXT("Quest.W01.FloodedArchive");

		// Quest mid-way: stage advanced, optional objective skipped.
		UMeridianQuestDefinition* Quest = MakeQuest(TEXT("Quest.W01.FloodedArchive"));
		FMeridianObjectiveUpdate Update;
		MeridianQuest::Start(Data.WorldProgress.QuestLog, *Quest);
		MeridianQuest::CompleteObjective(Data.WorldProgress.QuestLog, *Quest, TEXT("ReachTerrace"), Update);

		Data.Hub.UnlockedRoomIds.Add(TEXT("Hub.ArchiveWing"));
		Data.Train.bUnlocked = true;
		Data.Train.Resources.Add(TEXT("Resource.Fuel"), 40);
		Data.Narrative.ChoiceFlags.Add(TEXT("Choice.W01.Archive"), TEXT("Preserve"));
		Data.Journal.EvidenceIds.Add(TEXT("Evidence.W01.SealSequence"));
		Data.Journal.DossierConfidence.Add(TEXT("Species.Triceratops"), 40);

		Data.Settings.Audio.AmbienceVolume = 0.4f;
		Data.Settings.Audio.CreatureVolume = 0.9f;
		Data.Settings.Accessibility.SubtitleSize = EMeridianSubtitleSize::Large;
		Data.Settings.Accessibility.InteractHoldMode = EMeridianInputHoldMode::Toggle;
		Data.Settings.Accessibility.bHouseReducedIntensity = true;
		Data.LastSavedUtc = FDateTime(2026, 11, 30, 12, 0, 0);
		return Data;
	}

	TArray<uint8> MakeGarbage(int32 Num)
	{
		TArray<uint8> Bytes;
		Bytes.SetNumUninitialized(Num);
		for (int32 Index = 0; Index < Num; ++Index)
		{
			Bytes[Index] = static_cast<uint8>((Index * 37 + 11) & 0xFF);
		}
		return Bytes;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianSaveNewProfileTest, "Meridian.Save.NewProfileDefaults", MERIDIAN_TEST_FLAGS)
bool FMeridianSaveNewProfileTest::RunTest(const FString& Parameters)
{
	using namespace MeridianTest;
	const FMeridianSaveData Data = MeridianSave::MakeNewProfile(TEXT("Player1"));
	TestEqual(TEXT("schema version"), Data.SchemaVersion, MeridianSave::CurrentSchemaVersion);
	TestTrue(TEXT("starts at The Meridian"), Data.Player.CurrentWorldId == MeridianTags::World_W00_Meridian.GetTag());
	TestTrue(TEXT("starts at arrival concourse"), Data.Player.ArrivalPointId == MeridianTags::Arrival_Hub_Main.GetTag());
	TestTrue(TEXT("hub unlocked"), Data.WorldProgress.UnlockedWorldIds.HasTagExact(MeridianTags::World_W00_Meridian));
	TestTrue(TEXT("World 1 unlocked"), Data.WorldProgress.UnlockedWorldIds.HasTagExact(MeridianTags::World_W01_Echoes));
	TestEqual(TEXT("only hub + World 1 unlocked"), Data.WorldProgress.UnlockedWorldIds.Num(), 2);
	TestTrue(TEXT("subtitles on by default"), Data.Settings.Accessibility.bSubtitlesEnabled);
	ExpectResult(*this, TEXT("new profile valid"), MeridianSave::Validate(Data), EMeridianReason::None);

	TestFalse(TEXT("empty profile id rejected"), MeridianSave::IsValidProfileId(TEXT("")));
	TestFalse(TEXT("path characters rejected"), MeridianSave::IsValidProfileId(TEXT("../evil")));
	TestFalse(TEXT("over 32 chars rejected"), MeridianSave::IsValidProfileId(FString::ChrN(33, TEXT('a'))));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianSaveRoundTripTest, "Meridian.Save.RoundTripAllSections", MERIDIAN_TEST_FLAGS)
bool FMeridianSaveRoundTripTest::RunTest(const FString& Parameters)
{
	using namespace MeridianTest;
	const FMeridianSaveData Original = MakeRichProfile(*this, TEXT("RoundTrip"));
	ExpectResult(*this, TEXT("rich profile valid"), MeridianSave::Validate(Original), EMeridianReason::None);

	TArray<uint8> Bytes;
	if (!ExpectResult(*this, TEXT("encode"), MeridianSave::Encode(Original, Bytes), EMeridianReason::None))
	{
		return false;
	}
	TestTrue(TEXT("has header + payload"), Bytes.Num() > MeridianSave::EnvelopeHeaderSize);

	FMeridianSaveData Loaded;
	if (!ExpectResult(*this, TEXT("decode"), MeridianSave::Decode(Bytes, Loaded), EMeridianReason::None))
	{
		return false;
	}
	TestTrue(TEXT("every section identical after round trip"), MeridianSave::AreEquivalent(Original, Loaded));

	// Spot-check the Test Plan #5/#6 items explicitly so a failure names the system.
	TestEqual(TEXT("inventory persists"), MeridianInventory::GetQuantity(Loaded.Player.Inventory.Carried, TEXT("Item.AnchorFragment.W01")), 1);
	TestEqual(TEXT("storage persists"), MeridianInventory::GetQuantity(Loaded.Player.Inventory.Stored, TEXT("Item.ResearchNotes.W01")), 7);
	TestTrue(TEXT("quest stage persists"), Loaded.WorldProgress.QuestLog.Quests.FindChecked(TEXT("Quest.W01.FloodedArchive")).StageIndex == 1);
	TestTrue(TEXT("skipped optional objective persists"),
		Loaded.WorldProgress.QuestLog.GetObjectiveState(TEXT("Quest.W01.FloodedArchive"), TEXT("FindCache")) == EMeridianObjectiveState::Skipped);
	bool bAnchor = false;
	Loaded.WorldProgress.WorldState.GetBool(FMeridianWorldStateRegistry::Project(), TEXT("Anchor_Echoes_Restored"), bAnchor);
	TestTrue(TEXT("world state persists"), bAnchor);
	TestEqual(TEXT("ambience slider persists"), Loaded.Settings.Audio.AmbienceVolume, 0.4f);
	TestTrue(TEXT("accessibility persists"), Loaded.Settings.Accessibility.InteractHoldMode == EMeridianInputHoldMode::Toggle);

	// Sanity: the equivalence check actually detects a difference.
	Loaded.Settings.Audio.UiVolume = 0.1f;
	TestFalse(TEXT("AreEquivalent detects changes"), MeridianSave::AreEquivalent(Original, Loaded));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianSaveCorruptionTest, "Meridian.Save.CorruptionDetected", MERIDIAN_TEST_FLAGS)
bool FMeridianSaveCorruptionTest::RunTest(const FString& Parameters)
{
	using namespace MeridianTest;
	TArray<uint8> Good;
	if (!ExpectResult(*this, TEXT("encode fixture"), MeridianSave::Encode(MakeRichProfile(*this, TEXT("Corrupt")), Good), EMeridianReason::None))
	{
		return false;
	}
	FMeridianSaveData Out;

	TArray<uint8> Empty;
	ExpectResult(*this, TEXT("empty file"), MeridianSave::Decode(Empty, Out), EMeridianReason::SaveCorrupt);
	ExpectResult(*this, TEXT("garbage file"), MeridianSave::Decode(MakeGarbage(4096), Out), EMeridianReason::SaveCorrupt);

	TArray<uint8> Truncated = Good;
	Truncated.SetNum(Good.Num() / 2);
	ExpectResult(*this, TEXT("truncated (interrupted write)"), MeridianSave::Decode(Truncated, Out), EMeridianReason::SaveCorrupt);

	TArray<uint8> Flipped = Good;
	Flipped[Flipped.Num() - 10] ^= 0x5A;
	ExpectResult(*this, TEXT("single flipped payload byte"), MeridianSave::Decode(Flipped, Out), EMeridianReason::SaveCorrupt);

	TArray<uint8> FutureVersion = Good;
	FutureVersion[8] = static_cast<uint8>(MeridianSave::CurrentSchemaVersion + 1); // header SchemaVersion field
	ExpectResult(*this, TEXT("save from a newer build"), MeridianSave::Decode(FutureVersion, Out), EMeridianReason::SaveUnsupportedVersion);

	ExpectResult(*this, TEXT("intact file still decodes"), MeridianSave::Decode(Good, Out), EMeridianReason::None);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianSaveValidationTest, "Meridian.Save.InvalidDataNeverWritten", MERIDIAN_TEST_FLAGS)
bool FMeridianSaveValidationTest::RunTest(const FString& Parameters)
{
	using namespace MeridianTest;
	TArray<uint8> Bytes;

	FMeridianSaveData BadVolume = MeridianSave::MakeNewProfile(TEXT("Bad"));
	BadVolume.Settings.Audio.MusicVolume = 1.5f;
	ExpectResult(*this, TEXT("volume out of range"), MeridianSave::Encode(BadVolume, Bytes), EMeridianReason::SaveValidationFailed);
	TestEqual(TEXT("nothing encoded"), Bytes.Num(), 0);

	FMeridianSaveData LockedLocation = MeridianSave::MakeNewProfile(TEXT("Bad"));
	LockedLocation.Player.CurrentWorldId = MeridianTags::World_W05_DeepBlue;
	ExpectResult(*this, TEXT("standing in a locked world"), MeridianSave::Validate(LockedLocation), EMeridianReason::SaveValidationFailed);

	FMeridianSaveData BadStack = MeridianSave::MakeNewProfile(TEXT("Bad"));
	FMeridianItemStack Zero;
	Zero.ItemId = TEXT("Item.Test.Gem");
	Zero.Quantity = 0;
	BadStack.Player.Inventory.Carried.Add(Zero);
	ExpectResult(*this, TEXT("zero-quantity stack"), MeridianSave::Validate(BadStack), EMeridianReason::SaveValidationFailed);

	FMeridianSaveData BadProfileId = MeridianSave::MakeNewProfile(TEXT("has space"));
	ExpectResult(*this, TEXT("invalid profile id"), MeridianSave::Validate(BadProfileId), EMeridianReason::SaveValidationFailed);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianSaveMigrationTest, "Meridian.Save.MigrationChain", MERIDIAN_TEST_FLAGS)
bool FMeridianSaveMigrationTest::RunTest(const FString& Parameters)
{
	using namespace MeridianTest;

	// v1 profile: fields v2 added hold junk; v1 fields hold player choices that must survive.
	FMeridianSaveData V1 = MeridianSave::MakeNewProfile(TEXT("Legacy"));
	V1.SchemaVersion = 1;
	V1.Settings.Audio.MusicVolume = 0.3f;                    // existed in v1 -> keep
	V1.Settings.Accessibility.bReducedFlashes = true;        // existed in v1 -> keep
	V1.Settings.Audio.AmbienceVolume = 7.0f;                 // added in v2 -> reset to default
	V1.Settings.Accessibility.TextScale = 9.0f;              // added in v2 -> reset to default
	MeridianInventory::Add(V1.Player.Inventory.Stored, TEXT("Item.Test.Gem"), 1, 0); // added in v2 -> cleared

	ExpectResult(*this, TEXT("v1 -> v2"), MeridianSave::Migrate(V1), EMeridianReason::None);
	TestEqual(TEXT("now current"), V1.SchemaVersion, MeridianSave::CurrentSchemaVersion);
	TestEqual(TEXT("v1 music volume kept"), V1.Settings.Audio.MusicVolume, 0.3f);
	TestTrue(TEXT("v1 reduced flashes kept"), V1.Settings.Accessibility.bReducedFlashes);
	TestEqual(TEXT("v2 ambience defaulted"), V1.Settings.Audio.AmbienceVolume, 1.0f);
	TestEqual(TEXT("v2 text scale defaulted"), V1.Settings.Accessibility.TextScale, 1.0f);
	TestEqual(TEXT("v2 storage cleared"), V1.Player.Inventory.Stored.Num(), 0);
	ExpectResult(*this, TEXT("migrated profile valid"), MeridianSave::Validate(V1), EMeridianReason::None);

	FMeridianSaveData Future = MeridianSave::MakeNewProfile(TEXT("Future"));
	Future.SchemaVersion = MeridianSave::CurrentSchemaVersion + 1;
	ExpectResult(*this, TEXT("newer schema rejected"), MeridianSave::Migrate(Future), EMeridianReason::SaveUnsupportedVersion);

	FMeridianSaveData Zero = MeridianSave::MakeNewProfile(TEXT("Zero"));
	Zero.SchemaVersion = 0;
	ExpectResult(*this, TEXT("unknown schema 0 rejected"), MeridianSave::Migrate(Zero), EMeridianReason::SaveUnsupportedVersion);

	FMeridianSaveData Current = MeridianSave::MakeNewProfile(TEXT("Current"));
	const FMeridianSaveData Before = Current;
	ExpectResult(*this, TEXT("current version is a no-op"), MeridianSave::Migrate(Current), EMeridianReason::None);
	TestTrue(TEXT("no-op leaves data unchanged"), MeridianSave::AreEquivalent(Before, Current));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianSaveFallbackTest, "Meridian.Save.BackupFallbackRules", MERIDIAN_TEST_FLAGS)
bool FMeridianSaveFallbackTest::RunTest(const FString& Parameters)
{
	using namespace MeridianTest;
	FMeridianSaveData Older = MakeRichProfile(*this, TEXT("Fallback"));
	FMeridianSaveData Newer = Older;
	Newer.Settings.Audio.SfxVolume = 0.5f;

	TArray<uint8> OlderBytes;
	TArray<uint8> NewerBytes;
	if (!ExpectResult(*this, TEXT("encode older"), MeridianSave::Encode(Older, OlderBytes), EMeridianReason::None)
		|| !ExpectResult(*this, TEXT("encode newer"), MeridianSave::Encode(Newer, NewerBytes), EMeridianReason::None))
	{
		return false;
	}
	const TArray<uint8> Garbage = MakeGarbage(512);

	FMeridianSaveData Out;
	bool bUsedBackup = true;

	ExpectResult(*this, TEXT("primary ok"), MeridianSave::DecodeWithFallback(&NewerBytes, &OlderBytes, Out, bUsedBackup), EMeridianReason::None);
	TestFalse(TEXT("primary used"), bUsedBackup);
	TestTrue(TEXT("primary content"), MeridianSave::AreEquivalent(Out, Newer));

	ExpectResult(*this, TEXT("primary corrupt"), MeridianSave::DecodeWithFallback(&Garbage, &OlderBytes, Out, bUsedBackup), EMeridianReason::None);
	TestTrue(TEXT("backup used"), bUsedBackup);
	TestTrue(TEXT("backup content"), MeridianSave::AreEquivalent(Out, Older));

	ExpectResult(*this, TEXT("primary missing"), MeridianSave::DecodeWithFallback(nullptr, &OlderBytes, Out, bUsedBackup), EMeridianReason::None);
	TestTrue(TEXT("backup used when primary missing"), bUsedBackup);

	ExpectResult(*this, TEXT("both corrupt"), MeridianSave::DecodeWithFallback(&Garbage, &Garbage, Out, bUsedBackup), EMeridianReason::SaveCorrupt);
	ExpectResult(*this, TEXT("nothing saved"), MeridianSave::DecodeWithFallback(nullptr, nullptr, Out, bUsedBackup), EMeridianReason::SaveNotFound);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianSaveDiskTest, "Meridian.Save.DiskSlotsRotateAndRecover", MERIDIAN_TEST_FLAGS)
bool FMeridianSaveDiskTest::RunTest(const FString& Parameters)
{
	using namespace MeridianTest;
	const FString ProfileId = TEXT("AutomationDiskTest");
	UMeridianSaveSubsystem::DeleteProfileSlots(ProfileId);

	FMeridianSaveData Out;
	bool bUsedBackup = false;
	ExpectResult(*this, TEXT("no slots yet"), UMeridianSaveSubsystem::ReadProfileFromSlots(ProfileId, Out, bUsedBackup), EMeridianReason::SaveNotFound);

	FMeridianSaveData First = MakeRichProfile(*this, *ProfileId);
	FMeridianSaveData Second = First;
	Second.Settings.Audio.DialogueVolume = 0.6f;

	ExpectResult(*this, TEXT("first write"), UMeridianSaveSubsystem::WriteProfileToSlots(First), EMeridianReason::None);
	ExpectResult(*this, TEXT("second write"), UMeridianSaveSubsystem::WriteProfileToSlots(Second), EMeridianReason::None);
	TestTrue(TEXT("backup slot exists after second write"),
		UGameplayStatics::DoesSaveGameExist(MeridianSave::GetBackupSlotName(ProfileId), 0));

	ExpectResult(*this, TEXT("read latest"), UMeridianSaveSubsystem::ReadProfileFromSlots(ProfileId, Out, bUsedBackup), EMeridianReason::None);
	TestFalse(TEXT("primary used"), bUsedBackup);
	TestTrue(TEXT("latest content from disk"), MeridianSave::AreEquivalent(Out, Second));

	// Simulate a crash mid-write: primary file is now partial garbage.
	const TArray<uint8> Partial = MakeGarbage(100);
	TestTrue(TEXT("corrupt primary on disk"), UGameplayStatics::SaveDataToSlot(Partial, MeridianSave::GetPrimarySlotName(ProfileId), 0));
	ExpectResult(*this, TEXT("recover from backup"), UMeridianSaveSubsystem::ReadProfileFromSlots(ProfileId, Out, bUsedBackup), EMeridianReason::None);
	TestTrue(TEXT("backup used"), bUsedBackup);
	TestTrue(TEXT("backup is the previous good save"), MeridianSave::AreEquivalent(Out, First));

	// Saving again over a corrupt primary must not overwrite the good backup with garbage.
	ExpectResult(*this, TEXT("write over corrupt primary"), UMeridianSaveSubsystem::WriteProfileToSlots(Second), EMeridianReason::None);
	TArray<uint8> BackupBytes;
	UGameplayStatics::LoadDataFromSlot(BackupBytes, MeridianSave::GetBackupSlotName(ProfileId), 0);
	FMeridianSaveData BackupData;
	ExpectResult(*this, TEXT("backup still decodes"), MeridianSave::Decode(BackupBytes, BackupData), EMeridianReason::None);

	UMeridianSaveSubsystem::DeleteProfileSlots(ProfileId);
	TestFalse(TEXT("cleanup"), UGameplayStatics::DoesSaveGameExist(MeridianSave::GetPrimarySlotName(ProfileId), 0));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
