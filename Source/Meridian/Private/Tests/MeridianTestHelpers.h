#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Core/MeridianResult.h"
#include "Core/MeridianGameplayTags.h"
#include "Inventory/MeridianItemDefinition.h"
#include "Quest/MeridianQuestDefinition.h"
#include "World/MeridianWorldDefinition.h"
#include "UObject/Package.h"

/** Flags for every Meridian test: editor context (headless -nullrhi), project product filter. */
#define MERIDIAN_TEST_FLAGS (EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

namespace MeridianTest
{
	/** Asserts a result's success and reason in one line, with the result text in the failure message. */
	inline bool ExpectResult(FAutomationTestBase& Test, const TCHAR* What, const FMeridianResult& Result, EMeridianReason Expected)
	{
		const bool bExpectSuccess = Expected == EMeridianReason::None;
		const bool bMatches = Result.bSuccess == bExpectSuccess && Result.Reason == Expected;
		if (!bMatches)
		{
			const FString ExpectedName = StaticEnum<EMeridianReason>()->GetNameStringByValue(static_cast<int64>(Expected));
			Test.AddError(FString::Printf(TEXT("%s: expected %s, got %s"), What, *ExpectedName, *Result.ToString()));
		}
		return bMatches;
	}

	inline UMeridianWorldDefinition* MakeWorld(FGameplayTag WorldId, int32 Chapter, FGameplayTag ArrivalId, bool bWithMap = true)
	{
		UMeridianWorldDefinition* World = NewObject<UMeridianWorldDefinition>(GetTransientPackage());
		World->WorldId = WorldId;
		World->ChapterNumber = Chapter;
		World->DisplayName = FText::FromString(WorldId.ToString());
		World->DefaultArrivalPointId = ArrivalId;
		World->LockedExplanation = FText::FromString(TEXT("Restore the previous Anchor first."));
		if (bWithMap)
		{
			World->Map = TSoftObjectPtr<UWorld>(FSoftObjectPath(TEXT("/Game/AutomationTest/L_TestMap.L_TestMap")));
		}
		return World;
	}

	inline UMeridianItemDefinition* MakeItem(const TCHAR* ItemId, int32 MaxStack)
	{
		UMeridianItemDefinition* Item = NewObject<UMeridianItemDefinition>(GetTransientPackage());
		Item->ItemId = FName(ItemId);
		Item->DisplayName = FText::FromString(ItemId);
		Item->MaxStack = MaxStack;
		return Item;
	}

	inline FMeridianObjectiveDef Objective(const TCHAR* Id, bool bOptional = false)
	{
		FMeridianObjectiveDef Def;
		Def.ObjectiveId = FName(Id);
		Def.ObjectiveText = FText::FromString(Id);
		Def.bOptional = bOptional;
		return Def;
	}

	/**
	 * Two-stage test quest:
	 *   Stage "Arrive": ReachTerrace (required), FindCache (optional)
	 *   Stage "Archive": OpenArchive (required)
	 */
	inline UMeridianQuestDefinition* MakeQuest(const TCHAR* QuestId, TArray<FName> Prerequisites = {})
	{
		UMeridianQuestDefinition* Quest = NewObject<UMeridianQuestDefinition>(GetTransientPackage());
		Quest->QuestId = FName(QuestId);
		Quest->WorldId = MeridianTags::World_W01_Echoes;
		Quest->Title = FText::FromString(QuestId);
		Quest->PrerequisiteQuestIds = MoveTemp(Prerequisites);

		FMeridianQuestStageDef Arrive;
		Arrive.StageId = TEXT("Arrive");
		Arrive.Objectives = { Objective(TEXT("ReachTerrace")), Objective(TEXT("FindCache"), /*bOptional*/ true) };

		FMeridianQuestStageDef Archive;
		Archive.StageId = TEXT("Archive");
		Archive.Objectives = { Objective(TEXT("OpenArchive")) };

		Quest->Stages = { Arrive, Archive };
		return Quest;
	}
}

#endif // WITH_DEV_AUTOMATION_TESTS
