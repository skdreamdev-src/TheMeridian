#include "Tests/MeridianSliceFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Ability/MeridianAbilityDefinition.h"
#include "Ability/MeridianAbilityTypes.h"

namespace MeridianAbilityTest
{
	using MeridianSlice::MakeMemoryVision;

	FMeridianAbilityContext AtAnchorInEchoes()
	{
		FMeridianAbilityContext Context;
		Context.bUnlocked = true;
		Context.CurrentWorldId = MeridianTags::World_W01_Echoes;
		Context.bHasTarget = true;
		Context.TargetTags.AddTag(MeridianTags::AbilityTarget_MemoryAnchor);
		return Context;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianAbilityDefinitionTest, "Meridian.Ability.DefinitionValidation", MERIDIAN_TEST_FLAGS)
bool FMeridianAbilityDefinitionTest::RunTest(const FString& Parameters)
{
	using namespace MeridianTest;
	using namespace MeridianAbilityTest;
	ExpectResult(*this, TEXT("Memory Vision valid"), MakeMemoryVision()->Validate(), EMeridianReason::None);

	UMeridianAbilityDefinition* Def = MakeMemoryVision();
	Def->ActiveDurationSeconds = 0.0f;
	ExpectResult(*this, TEXT("timed without duration"), Def->Validate(), EMeridianReason::InvalidArgument);

	Def = MakeMemoryVision();
	Def->UsableInWorlds.Reset();
	Def->UsableInWorlds.AddTag(MeridianTags::World_W02_LastSignal);
	ExpectResult(*this, TEXT("home world not usable"), Def->Validate(), EMeridianReason::InvalidArgument);

	Def = MakeMemoryVision();
	Def->RequiredTargetTags.Reset();
	ExpectResult(*this, TEXT("target required but no target tags"), Def->Validate(), EMeridianReason::InvalidArgument);

	Def = MakeMemoryVision();
	Def->MaxCharges = 0;
	Def->ChargeRechargeSeconds = 5.0f;
	ExpectResult(*this, TEXT("recharge without charges"), Def->Validate(), EMeridianReason::InvalidArgument);

	Def = MakeMemoryVision();
	Def->AbilityId = MeridianTags::World_W01_Echoes; // not an ability ID
	ExpectResult(*this, TEXT("non-ability ID"), Def->Validate(), EMeridianReason::InvalidArgument);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianAbilityActivationRulesTest, "Meridian.Ability.ActivationAndTargetFailure", MERIDIAN_TEST_FLAGS)
bool FMeridianAbilityActivationRulesTest::RunTest(const FString& Parameters)
{
	using namespace MeridianTest;
	using namespace MeridianAbilityTest;
	const UMeridianAbilityDefinition* Def = MakeMemoryVision();
	FMeridianAbilityRuntime Runtime = MeridianAbility::MakeInitial(*Def);
	TestEqual(TEXT("starts with full charges"), Runtime.Charges, 2);

	// Each rejection consumes nothing.
	FMeridianAbilityContext Locked = AtAnchorInEchoes();
	Locked.bUnlocked = false;
	ExpectResult(*this, TEXT("locked"), MeridianAbility::Activate(Runtime, *Def, 0.0, Locked), EMeridianReason::AbilityLocked);

	FMeridianAbilityContext WrongWorld = AtAnchorInEchoes();
	WrongWorld.CurrentWorldId = MeridianTags::World_W00_Meridian;
	ExpectResult(*this, TEXT("not authored for the hub"), MeridianAbility::Activate(Runtime, *Def, 0.0, WrongWorld), EMeridianReason::AbilityNotUsableInWorld);

	FMeridianAbilityContext NoTarget = AtAnchorInEchoes();
	NoTarget.bHasTarget = false;
	NoTarget.TargetTags.Reset();
	ExpectResult(*this, TEXT("no target"), MeridianAbility::Activate(Runtime, *Def, 0.0, NoTarget), EMeridianReason::AbilityTargetRequired);

	FMeridianAbilityContext WrongTarget = AtAnchorInEchoes();
	WrongTarget.TargetTags.Reset();
	ExpectResult(*this, TEXT("target is not a memory anchor"), MeridianAbility::Activate(Runtime, *Def, 0.0, WrongTarget), EMeridianReason::AbilityInvalidTarget);

	TestEqual(TEXT("rejections consumed no charge"), Runtime.Charges, 2);
	TestEqual(TEXT("rejections started no cooldown"), MeridianAbility::GetCooldownRemaining(Runtime, 0.0), 0.0);

	// Check order: locked wins over every other problem.
	FMeridianAbilityContext Everything = NoTarget;
	Everything.bUnlocked = false;
	Everything.CurrentWorldId = MeridianTags::World_W03_House;
	ExpectResult(*this, TEXT("locked reported first"), MeridianAbility::CanActivate(Runtime, *Def, 0.0, Everything), EMeridianReason::AbilityLocked);

	// Valid activation.
	ExpectResult(*this, TEXT("activate at anchor"), MeridianAbility::Activate(Runtime, *Def, 0.0, AtAnchorInEchoes()), EMeridianReason::None);
	TestTrue(TEXT("active"), Runtime.bActive);
	TestEqual(TEXT("one charge used"), Runtime.Charges, 1);
	ExpectResult(*this, TEXT("already active"), MeridianAbility::Activate(Runtime, *Def, 1.0, AtAnchorInEchoes()), EMeridianReason::AbilityAlreadyActive);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianAbilityTimingTest, "Meridian.Ability.CooldownChargesCancel", MERIDIAN_TEST_FLAGS)
bool FMeridianAbilityTimingTest::RunTest(const FString& Parameters)
{
	using namespace MeridianTest;
	using namespace MeridianAbilityTest;
	const UMeridianAbilityDefinition* Def = MakeMemoryVision();
	FMeridianAbilityRuntime Runtime = MeridianAbility::MakeInitial(*Def);
	const FMeridianAbilityContext Ok = AtAnchorInEchoes();

	// Timed activation ends by itself.
	MeridianAbility::Activate(Runtime, *Def, 10.0, Ok);
	TestFalse(TEXT("still active before duration"), MeridianAbility::Update(Runtime, *Def, 17.9));
	TestTrue(TEXT("ends at duration"), MeridianAbility::Update(Runtime, *Def, 18.0));
	TestFalse(TEXT("inactive after duration"), Runtime.bActive);
	ExpectResult(*this, TEXT("cancel when not active"), MeridianAbility::Cancel(Runtime, *Def, 18.5), EMeridianReason::AbilityNotActive);

	// Cooldown starts at activation; cancel ends early but refunds nothing.
	ExpectResult(*this, TEXT("second activation"), MeridianAbility::Activate(Runtime, *Def, 20.0, Ok), EMeridianReason::None);
	ExpectResult(*this, TEXT("cancel"), MeridianAbility::Cancel(Runtime, *Def, 21.0), EMeridianReason::None);
	TestFalse(TEXT("cancelled"), Runtime.bActive);
	TestEqual(TEXT("cancel did not refund the charge"), Runtime.Charges, 0);
	ExpectResult(*this, TEXT("cooldown still running after cancel"), MeridianAbility::CanActivate(Runtime, *Def, 21.5, Ok), EMeridianReason::AbilityOnCooldown);
	ExpectResult(*this, TEXT("out of charges after cooldown"), MeridianAbility::CanActivate(Runtime, *Def, 22.0, Ok), EMeridianReason::AbilityNoCharges);

	// No time-based recharge for Memory Vision: only an explicit restore (checkpoint/anchor).
	MeridianAbility::Update(Runtime, *Def, 1000.0);
	TestEqual(TEXT("no recharge over time"), Runtime.Charges, 0);
	MeridianAbility::RestoreCharges(Runtime, *Def);
	TestEqual(TEXT("restore refills"), Runtime.Charges, 2);

	// Time-based recharge: one charge per interval, never above the maximum.
	UMeridianAbilityDefinition* Pulse = MakeMemoryVision();
	Pulse->Activation = EMeridianAbilityActivation::Instant;
	Pulse->ActiveDurationSeconds = 0.0f;
	Pulse->CooldownSeconds = 0.0f;
	Pulse->MaxCharges = 2;
	Pulse->ChargeRechargeSeconds = 10.0f;
	FMeridianAbilityRuntime PulseRuntime = MeridianAbility::MakeInitial(*Pulse);
	MeridianAbility::Activate(PulseRuntime, *Pulse, 0.0, Ok);
	MeridianAbility::Activate(PulseRuntime, *Pulse, 1.0, Ok);
	TestEqual(TEXT("both charges used"), PulseRuntime.Charges, 0);
	TestFalse(TEXT("instant abilities are never active"), PulseRuntime.bActive);
	MeridianAbility::Update(PulseRuntime, *Pulse, 9.9);
	TestEqual(TEXT("no charge before interval"), PulseRuntime.Charges, 0);
	MeridianAbility::Update(PulseRuntime, *Pulse, 10.0);
	TestEqual(TEXT("first charge back at 10s"), PulseRuntime.Charges, 1);
	MeridianAbility::Update(PulseRuntime, *Pulse, 500.0);
	TestEqual(TEXT("capped at max"), PulseRuntime.Charges, 2);
	TestEqual(TEXT("recharge timer stops when full"), PulseRuntime.NextChargeTime, 0.0);

	// Toggle stays active until cancelled.
	UMeridianAbilityDefinition* Toggle = MakeMemoryVision();
	Toggle->Activation = EMeridianAbilityActivation::Toggle;
	Toggle->ActiveDurationSeconds = 0.0f;
	ExpectResult(*this, TEXT("toggle definition valid"), Toggle->Validate(), EMeridianReason::None);
	FMeridianAbilityRuntime ToggleRuntime = MeridianAbility::MakeInitial(*Toggle);
	MeridianAbility::Activate(ToggleRuntime, *Toggle, 0.0, Ok);
	TestFalse(TEXT("toggle does not expire"), MeridianAbility::Update(ToggleRuntime, *Toggle, 10000.0));
	ExpectResult(*this, TEXT("toggle off"), MeridianAbility::Cancel(ToggleRuntime, *Toggle, 10000.0), EMeridianReason::None);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
