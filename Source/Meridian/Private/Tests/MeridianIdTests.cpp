#include "Tests/MeridianTestHelpers.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Core/MeridianIds.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianIdsWorldTagsTest, "Meridian.Ids.WorldTagsMatchDesign", MERIDIAN_TEST_FLAGS)
bool FMeridianIdsWorldTagsTest::RunTest(const FString& Parameters)
{
	// Exact strings from ProjectBrief (save schema + system contracts). Changing them breaks saves.
	const TArray<FString> Expected = {
		TEXT("World.W00.Meridian"), TEXT("World.W01.Echoes"), TEXT("World.W02.LastSignal"), TEXT("World.W03.House"),
		TEXT("World.W04.WildEarth"), TEXT("World.W05.DeepBlue"), TEXT("World.W06.LastTrain"),
		TEXT("World.W07.Dreamwalker"), TEXT("World.W08.Primeval")
	};
	const TArray<FGameplayTag> Worlds = MeridianTags::GetAllWorldIds();
	if (!TestEqual(TEXT("world count"), Worlds.Num(), Expected.Num()))
	{
		return false;
	}
	for (int32 Index = 0; Index < Worlds.Num(); ++Index)
	{
		TestTrue(FString::Printf(TEXT("world %d valid"), Index), Worlds[Index].IsValid());
		TestEqual(FString::Printf(TEXT("world %d name"), Index), Worlds[Index].ToString(), Expected[Index]);
		TestTrue(FString::Printf(TEXT("world %d is requestable by name"), Index),
			FGameplayTag::RequestGameplayTag(FName(*Expected[Index]), /*ErrorIfNotFound*/ false) == Worlds[Index]);
	}
	TestEqual(TEXT("hub arrival"), MeridianTags::Arrival_Hub_Main.GetTag().ToString(), FString(TEXT("Arrival.Hub.Main")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianIdsAbilityTagsTest, "Meridian.Ids.EightUniqueAbilities", MERIDIAN_TEST_FLAGS)
bool FMeridianIdsAbilityTagsTest::RunTest(const FString& Parameters)
{
	const TArray<FGameplayTag> Abilities = MeridianTags::GetAllAbilityIds();
	TestEqual(TEXT("ability count"), Abilities.Num(), 8);
	TSet<FGameplayTag> Unique(Abilities);
	TestEqual(TEXT("abilities are unique"), Unique.Num(), 8);
	for (const FGameplayTag& Ability : Abilities)
	{
		TestTrue(Ability.ToString() + TEXT(" valid and in Ability.*"), Ability.IsValid() && Ability.ToString().StartsWith(TEXT("Ability.")));
	}
	TestEqual(TEXT("C9 decision"), MeridianTags::Ability_TrainCommand.GetTag().ToString(), FString(TEXT("Ability.TrainCommand")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianIdsNamespacedIdTest, "Meridian.Ids.NamespacedIdValidation", MERIDIAN_TEST_FLAGS)
bool FMeridianIdsNamespacedIdTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("quest ok"), MeridianIds::IsValidNamespacedId(TEXT("Quest.W01.ArchiveEntry"), TEXT("Quest")));
	TestTrue(TEXT("item ok"), MeridianIds::IsValidNamespacedId(TEXT("Item.AnchorFragment.W01"), TEXT("Item")));
	TestFalse(TEXT("wrong prefix"), MeridianIds::IsValidNamespacedId(TEXT("Item.AnchorFragment.W01"), TEXT("Quest")));
	TestFalse(TEXT("prefix is case sensitive"), MeridianIds::IsValidNamespacedId(TEXT("item.Gem"), TEXT("Item")));
	TestFalse(TEXT("single segment"), MeridianIds::IsValidNamespacedId(TEXT("Quest"), TEXT("Quest")));
	TestFalse(TEXT("empty segment"), MeridianIds::IsValidNamespacedId(TEXT("Quest..A"), TEXT("Quest")));
	TestFalse(TEXT("trailing dot"), MeridianIds::IsValidNamespacedId(TEXT("Quest.A."), TEXT("Quest")));
	TestFalse(TEXT("space"), MeridianIds::IsValidNamespacedId(TEXT("Quest.Bad Id"), TEXT("Quest")));
	TestFalse(TEXT("none"), MeridianIds::IsValidNamespacedId(NAME_None, TEXT("")));
	TestTrue(TEXT("local ok"), MeridianIds::IsValidLocalId(TEXT("ReachTerrace_2")));
	TestFalse(TEXT("local with dot"), MeridianIds::IsValidLocalId(TEXT("Reach.Terrace")));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
