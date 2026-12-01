#include "Tests/MeridianTestHelpers.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "World/MeridianTravelTypes.h"
#include "World/MeridianWorldStateTypes.h"

// ---------------------------------------------------------------------------------------------
// World definitions

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianWorldDefinitionValidationTest, "Meridian.World.DefinitionValidation", MERIDIAN_TEST_FLAGS)
bool FMeridianWorldDefinitionValidationTest::RunTest(const FString& Parameters)
{
	using namespace MeridianTest;

	UMeridianWorldDefinition* Good = MakeWorld(MeridianTags::World_W01_Echoes, 1, MeridianTags::Arrival_W01_CanopyApproach);
	ExpectResult(*this, TEXT("complete definition"), Good->Validate(), EMeridianReason::None);
	TestTrue(TEXT("primary asset type"), Good->GetPrimaryAssetId().PrimaryAssetType == UMeridianWorldDefinition::PrimaryAssetType);

	UMeridianWorldDefinition* NoMap = MakeWorld(MeridianTags::World_W01_Echoes, 1, MeridianTags::Arrival_W01_CanopyApproach, /*bWithMap*/ false);
	ExpectResult(*this, TEXT("missing map"), NoMap->Validate(), EMeridianReason::InvalidArgument);

	UMeridianWorldDefinition* WrongIdType = MakeWorld(MeridianTags::Ability_MemoryVision, 1, MeridianTags::Arrival_W01_CanopyApproach);
	ExpectResult(*this, TEXT("non-World tag as WorldId"), WrongIdType->Validate(), EMeridianReason::InvalidArgument);

	UMeridianWorldDefinition* NoExplanation = MakeWorld(MeridianTags::World_W02_LastSignal, 2, MeridianTags::Arrival_Hub_Main);
	NoExplanation->LockedExplanation = FText::GetEmpty();
	ExpectResult(*this, TEXT("chapter without locked explanation"), NoExplanation->Validate(), EMeridianReason::InvalidArgument);

	UMeridianWorldDefinition* Hub = MakeWorld(MeridianTags::World_W00_Meridian, 0, MeridianTags::Arrival_Hub_Main);
	Hub->LockedExplanation = FText::GetEmpty();
	ExpectResult(*this, TEXT("hub does not need a locked explanation"), Hub->Validate(), EMeridianReason::None);
	return true;
}

// ---------------------------------------------------------------------------------------------
// World state

namespace
{
	FMeridianWorldStateRegistry MakeTestRegistry(FAutomationTestBase& Test)
	{
		FMeridianWorldStateRegistry Registry;

		FMeridianStateKeyDef Flag;
		Flag.Key = TEXT("Test_Flag");
		Flag.Type = EMeridianStateType::Bool;
		Flag.Description = TEXT("test bool");
		MeridianTest::ExpectResult(Test, TEXT("register bool"), Registry.Register(Flag), EMeridianReason::None);

		FMeridianStateKeyDef Trust;
		Trust.Key = TEXT("Test_Trust");
		Trust.Type = EMeridianStateType::Int;
		Trust.Description = TEXT("test int, like Train_Crew_Trust");
		Trust.MinInt = -5;
		Trust.MaxInt = 5;
		Trust.DefaultInt = 0;
		MeridianTest::ExpectResult(Test, TEXT("register int"), Registry.Register(Trust), EMeridianReason::None);

		FMeridianStateKeyDef Corridor;
		Corridor.Key = TEXT("Test_Corridor");
		Corridor.Type = EMeridianStateType::Enum;
		Corridor.Description = TEXT("test enum, like WildEarth_Corridor_Status");
		Corridor.EnumValues = { TEXT("Broken"), TEXT("Partial"), TEXT("Restored") };
		MeridianTest::ExpectResult(Test, TEXT("register enum"), Registry.Register(Corridor), EMeridianReason::None);

		return Registry;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianWorldStateRegistryTest, "Meridian.World.StateRegistryRules", MERIDIAN_TEST_FLAGS)
bool FMeridianWorldStateRegistryTest::RunTest(const FString& Parameters)
{
	using namespace MeridianTest;
	FMeridianWorldStateRegistry Registry = MakeTestRegistry(*this);

	FMeridianStateKeyDef Duplicate;
	Duplicate.Key = TEXT("Test_Flag");
	Duplicate.Description = TEXT("dup");
	ExpectResult(*this, TEXT("duplicate key"), Registry.Register(Duplicate), EMeridianReason::InvalidArgument);

	FMeridianStateKeyDef Undocumented;
	Undocumented.Key = TEXT("Test_Hidden");
	ExpectResult(*this, TEXT("key without description (hidden boolean)"), Registry.Register(Undocumented), EMeridianReason::InvalidArgument);

	FMeridianStateKeyDef BadRange;
	BadRange.Key = TEXT("Test_BadRange");
	BadRange.Type = EMeridianStateType::Int;
	BadRange.Description = TEXT("default outside range");
	BadRange.MinInt = 1;
	BadRange.MaxInt = 3;
	BadRange.DefaultInt = 0;
	ExpectResult(*this, TEXT("int default outside range"), Registry.Register(BadRange), EMeridianReason::InvalidArgument);

	FMeridianStateKeyDef EmptyEnum;
	EmptyEnum.Key = TEXT("Test_EmptyEnum");
	EmptyEnum.Type = EMeridianStateType::Enum;
	EmptyEnum.Description = TEXT("no values");
	ExpectResult(*this, TEXT("enum without values"), Registry.Register(EmptyEnum), EMeridianReason::InvalidArgument);

	// Project registry: exactly the keys the active milestone needs.
	const FMeridianStateKeyDef* Anchor = FMeridianWorldStateRegistry::Project().Find(TEXT("Anchor_Echoes_Restored"));
	if (TestNotNull(TEXT("Anchor_Echoes_Restored registered"), Anchor))
	{
		TestTrue(TEXT("Anchor_Echoes_Restored is bool"), Anchor->Type == EMeridianStateType::Bool);
		TestFalse(TEXT("Anchor_Echoes_Restored default false"), Anchor->DefaultBool);
	}
	const FMeridianStateKeyDef* SignalAnchor = FMeridianWorldStateRegistry::Project().Find(TEXT("Anchor_LastSignal_Restored"));
	TestTrue(TEXT("Anchor_LastSignal_Restored registered as a bool defaulting to false (chapter 2)"),
		SignalAnchor && SignalAnchor->Type == EMeridianStateType::Bool && !SignalAnchor->DefaultBool);
	const FMeridianStateKeyDef* Thread = FMeridianWorldStateRegistry::Project().Find(TEXT("House_MemoryThread_Resolved"));
	TestTrue(TEXT("House_MemoryThread_Resolved registered as an enum starting Unresolved (chapter 3)"),
		Thread && Thread->Type == EMeridianStateType::Enum && Thread->EnumValues.Num() >= 2 && Thread->EnumValues[0] == FName(TEXT("Unresolved")));
	const FMeridianStateKeyDef* Corridor = FMeridianWorldStateRegistry::Project().Find(TEXT("WildEarth_Corridor_Status"));
	TestTrue(TEXT("WildEarth_Corridor_Status registered as an enum starting Blocked (chapter 4)"),
		Corridor && Corridor->Type == EMeridianStateType::Enum && Corridor->EnumValues.Num() >= 2 && Corridor->EnumValues[0] == FName(TEXT("Blocked")));
	const FMeridianStateKeyDef* Station = FMeridianWorldStateRegistry::Project().Find(TEXT("DeepBlue_Station_Status"));
	TestTrue(TEXT("DeepBlue_Station_Status registered as an enum starting Silent (chapter 5)"),
		Station && Station->Type == EMeridianStateType::Enum && Station->EnumValues.Num() >= 2 && Station->EnumValues[0] == FName(TEXT("Silent")));
	const FMeridianStateKeyDef* Trust = FMeridianWorldStateRegistry::Project().Find(TEXT("Train_Crew_Trust"));
	TestTrue(TEXT("Train_Crew_Trust registered as an int 0-10 starting at 3 (chapter 6)"),
		Trust && Trust->Type == EMeridianStateType::Int && Trust->MinInt == 0 && Trust->MaxInt == 10 && Trust->DefaultInt == 3);
	const FMeridianStateKeyDef* Mastery = FMeridianWorldStateRegistry::Project().Find(TEXT("Dreamwalker_RuleMastery"));
	TestTrue(TEXT("Dreamwalker_RuleMastery registered as an enum starting Unproven (chapter 7)"),
		Mastery && Mastery->Type == EMeridianStateType::Enum && Mastery->EnumValues.Num() == 2 && Mastery->EnumValues[0] == FName(TEXT("Unproven"))
		&& Mastery->EnumValues[1] == FName(TEXT("Mastered")));
	const FMeridianStateKeyDef* Convergence = FMeridianWorldStateRegistry::Project().Find(TEXT("Convergence_Choice"));
	TestTrue(TEXT("Convergence_Choice registered as an enum starting Undecided, with the three ending families (finale)"),
		Convergence && Convergence->Type == EMeridianStateType::Enum && Convergence->EnumValues.Num() == 4 && Convergence->EnumValues[0] == FName(TEXT("Undecided")));
	const FMeridianStateKeyDef* TrialBest = FMeridianWorldStateRegistry::Project().Find(TEXT("Dream_TrialBestTenths"));
	TestTrue(TEXT("Dream_TrialBestTenths registered as an Int starting at 0 (the Turning Room trial, decision 0018)"),
		TrialBest && TrialBest->Type == EMeridianStateType::Int && TrialBest->DefaultInt == 0 && TrialBest->MinInt == 0);
	TestEqual(TEXT("project registry key count (chapters 1-7, the trial's best time and the finale; Primeval's evidence set lives in the journal)"),
		FMeridianWorldStateRegistry::Project().Num(), 9);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianWorldStateStoreTest, "Meridian.World.StateStoreTypedAccess", MERIDIAN_TEST_FLAGS)
bool FMeridianWorldStateStoreTest::RunTest(const FString& Parameters)
{
	using namespace MeridianTest;
	const FMeridianWorldStateRegistry Registry = MakeTestRegistry(*this);
	FMeridianWorldStateStore Store;

	bool Flag = true;
	ExpectResult(*this, TEXT("get unset bool"), Store.GetBool(Registry, TEXT("Test_Flag"), Flag), EMeridianReason::None);
	TestFalse(TEXT("unset bool returns default"), Flag);

	int32 Trust = 99;
	ExpectResult(*this, TEXT("get unset int"), Store.GetInt(Registry, TEXT("Test_Trust"), Trust), EMeridianReason::None);
	TestEqual(TEXT("unset int returns default"), Trust, 0);

	FName Corridor;
	ExpectResult(*this, TEXT("get unset enum"), Store.GetEnum(Registry, TEXT("Test_Corridor"), Corridor), EMeridianReason::None);
	TestEqual(TEXT("unset enum returns first value"), Corridor, FName(TEXT("Broken")));

	ExpectResult(*this, TEXT("set bool"), Store.SetBool(Registry, TEXT("Test_Flag"), true), EMeridianReason::None);
	Store.GetBool(Registry, TEXT("Test_Flag"), Flag);
	TestTrue(TEXT("bool round trip"), Flag);

	ExpectResult(*this, TEXT("set int in range"), Store.SetInt(Registry, TEXT("Test_Trust"), -5), EMeridianReason::None);
	ExpectResult(*this, TEXT("set int above range"), Store.SetInt(Registry, TEXT("Test_Trust"), 6), EMeridianReason::StateValueOutOfRange);
	Store.GetInt(Registry, TEXT("Test_Trust"), Trust);
	TestEqual(TEXT("rejected int did not overwrite"), Trust, -5);

	ExpectResult(*this, TEXT("set enum allowed"), Store.SetEnum(Registry, TEXT("Test_Corridor"), TEXT("Restored")), EMeridianReason::None);
	ExpectResult(*this, TEXT("set enum not allowed"), Store.SetEnum(Registry, TEXT("Test_Corridor"), TEXT("Destroyed")), EMeridianReason::StateValueOutOfRange);

	ExpectResult(*this, TEXT("unregistered key"), Store.SetBool(Registry, TEXT("Secret_Flag"), true), EMeridianReason::UnregisteredStateKey);
	ExpectResult(*this, TEXT("type mismatch"), Store.SetInt(Registry, TEXT("Test_Flag"), 1), EMeridianReason::StateTypeMismatch);
	TestFalse(TEXT("unregistered key never stored"), Store.Values.Contains(TEXT("Secret_Flag")));

	ExpectResult(*this, TEXT("store validates"), Store.ValidateAgainst(Registry), EMeridianReason::None);
	Store.Values.FindOrAdd(TEXT("Removed_Key")).Type = EMeridianStateType::Bool;
	ExpectResult(*this, TEXT("stale key detected"), Store.ValidateAgainst(Registry), EMeridianReason::SaveValidationFailed);
	return true;
}

// ---------------------------------------------------------------------------------------------
// Travel state machine

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianTravelValidationTest, "Meridian.World.TravelValidation", MERIDIAN_TEST_FLAGS)
bool FMeridianTravelValidationTest::RunTest(const FString& Parameters)
{
	using namespace MeridianTest;

	FMeridianTravelStateMachine Machine;
	Machine.CurrentWorldId = MeridianTags::World_W00_Meridian;
	Machine.CurrentArrivalPointId = MeridianTags::Arrival_Hub_Main;

	FGameplayTagContainer Unlocked;
	Unlocked.AddTag(MeridianTags::World_W00_Meridian);
	Unlocked.AddTag(MeridianTags::World_W01_Echoes);

	UMeridianWorldDefinition* Hub = MakeWorld(MeridianTags::World_W00_Meridian, 0, MeridianTags::Arrival_Hub_Main);
	UMeridianWorldDefinition* Echoes = MakeWorld(MeridianTags::World_W01_Echoes, 1, MeridianTags::Arrival_W01_CanopyApproach);
	UMeridianWorldDefinition* LastSignal = MakeWorld(MeridianTags::World_W02_LastSignal, 2, MeridianTags::Arrival_Hub_Main);
	UMeridianWorldDefinition* EchoesNoMap = MakeWorld(MeridianTags::World_W01_Echoes, 1, MeridianTags::Arrival_W01_CanopyApproach, false);

	ExpectResult(*this, TEXT("unknown world"), Machine.CanTravel(nullptr, Unlocked), EMeridianReason::UnknownWorld);
	ExpectResult(*this, TEXT("locked world"), Machine.CanTravel(LastSignal, Unlocked), EMeridianReason::WorldLocked);
	ExpectResult(*this, TEXT("already there"), Machine.CanTravel(Hub, Unlocked), EMeridianReason::AlreadyInWorld);
	ExpectResult(*this, TEXT("missing map"), Machine.CanTravel(EchoesNoMap, Unlocked), EMeridianReason::MissingMapReference);
	ExpectResult(*this, TEXT("unlocked world"), Machine.CanTravel(Echoes, Unlocked), EMeridianReason::None);
	TestFalse(TEXT("CanTravel changes nothing"), Machine.IsTransitioning());

	ExpectResult(*this, TEXT("complete while idle"), Machine.Complete(), EMeridianReason::NoTravelInProgress);
	ExpectResult(*this, TEXT("fail while idle"), Machine.Fail(), EMeridianReason::NoTravelInProgress);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianTravelLifecycleTest, "Meridian.World.TravelLifecycle", MERIDIAN_TEST_FLAGS)
bool FMeridianTravelLifecycleTest::RunTest(const FString& Parameters)
{
	using namespace MeridianTest;

	FMeridianTravelStateMachine Machine;
	Machine.CurrentWorldId = MeridianTags::World_W00_Meridian;
	Machine.CurrentArrivalPointId = MeridianTags::Arrival_Hub_Main;

	FGameplayTagContainer Unlocked;
	Unlocked.AddTag(MeridianTags::World_W00_Meridian);
	Unlocked.AddTag(MeridianTags::World_W01_Echoes);

	UMeridianWorldDefinition* Hub = MakeWorld(MeridianTags::World_W00_Meridian, 0, MeridianTags::Arrival_Hub_Main);
	UMeridianWorldDefinition* Echoes = MakeWorld(MeridianTags::World_W01_Echoes, 1, MeridianTags::Arrival_W01_CanopyApproach);

	// Success path with default arrival point.
	ExpectResult(*this, TEXT("begin"), Machine.Begin(Echoes, FGameplayTag(), Unlocked), EMeridianReason::None);
	TestTrue(TEXT("transitioning"), Machine.IsTransitioning());
	TestTrue(TEXT("default arrival used"), Machine.Pending.ToArrivalPointId == MeridianTags::Arrival_W01_CanopyApproach.GetTag());
	TestTrue(TEXT("safe restore point recorded"), Machine.Pending.FromWorldId == MeridianTags::World_W00_Meridian.GetTag());
	TestTrue(TEXT("location unchanged during transition"), Machine.CurrentWorldId == MeridianTags::World_W00_Meridian.GetTag());

	ExpectResult(*this, TEXT("duplicate request rejected"), Machine.Begin(Hub, FGameplayTag(), Unlocked), EMeridianReason::TravelAlreadyInProgress);
	ExpectResult(*this, TEXT("duplicate takes precedence over invalid destination"), Machine.CanTravel(nullptr, Unlocked), EMeridianReason::TravelAlreadyInProgress);

	ExpectResult(*this, TEXT("complete"), Machine.Complete(), EMeridianReason::None);
	TestFalse(TEXT("idle after complete"), Machine.IsTransitioning());
	TestTrue(TEXT("now in Echoes"), Machine.CurrentWorldId == MeridianTags::World_W01_Echoes.GetTag());
	TestTrue(TEXT("at Echoes arrival"), Machine.CurrentArrivalPointId == MeridianTags::Arrival_W01_CanopyApproach.GetTag());

	// Failure path: return to hub fails mid-load -> stay in Echoes, no stuck transition.
	ExpectResult(*this, TEXT("begin return"), Machine.Begin(Hub, MeridianTags::Arrival_Hub_Main, Unlocked), EMeridianReason::None);
	ExpectResult(*this, TEXT("fail"), Machine.Fail(), EMeridianReason::None);
	TestFalse(TEXT("idle after fail"), Machine.IsTransitioning());
	TestTrue(TEXT("safe restore: still in Echoes"), Machine.CurrentWorldId == MeridianTags::World_W01_Echoes.GetTag());
	TestTrue(TEXT("safe restore: same arrival"), Machine.CurrentArrivalPointId == MeridianTags::Arrival_W01_CanopyApproach.GetTag());

	// Retry after failure works.
	ExpectResult(*this, TEXT("retry after failure"), Machine.Begin(Hub, FGameplayTag(), Unlocked), EMeridianReason::None);
	ExpectResult(*this, TEXT("complete retry"), Machine.Complete(), EMeridianReason::None);
	TestTrue(TEXT("back at hub"), Machine.CurrentWorldId == MeridianTags::World_W00_Meridian.GetTag());
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
