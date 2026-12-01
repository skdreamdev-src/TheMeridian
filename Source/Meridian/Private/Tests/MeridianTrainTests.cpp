#include "Tests/MeridianTestHelpers.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Save/MeridianSaveTypes.h"
#include "Train/MeridianTrainTypes.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianTrainPowerTest, "Meridian.Train.PowerPlansAreUnderstandable", MERIDIAN_TEST_FLAGS)
bool FMeridianTrainPowerTest::RunTest(const FString& Parameters)
{
	using namespace MeridianTest;
	using namespace MeridianTrain;
	// Every preset spends exactly the budget: a trade, never free power.
	EMeridianPowerPreset Preset = EMeridianPowerPreset::Balanced;
	TSet<EMeridianPowerPreset> Seen;
	for (int32 Step = 0; Step < 5; ++Step)
	{
		TestEqual(*FString::Printf(TEXT("preset %d spends the whole budget"), static_cast<int32>(Preset)), Total(PlanFor(Preset)), PowerBudget);
		Seen.Add(Preset);
		Preset = Next(Preset);
	}
	TestEqual(TEXT("cycling visits all five presets"), Seen.Num(), 5);
	TestEqual(TEXT("and comes back round"), Preset, EMeridianPowerPreset::Balanced);

	FMeridianPowerNeeds SnowPass;
	SnowPass.MinHeating = 2;
	SnowPass.MinPropulsion = 2;
	SnowPass.Purpose = FText::FromString(TEXT("The snow pass"));
	FText Refusal;
	ExpectResult(*this, TEXT("Survey has too little heat for the snow pass"), Meets(PlanFor(EMeridianPowerPreset::Survey), SnowPass, Refusal), EMeridianReason::TrainPowerShort);
	TestTrue(TEXT("the refusal names the purpose, the shortfall and the fix"), Refusal.ToString().Contains(TEXT("The snow pass needs 2 heat (the plan gives 1)"))
		&& Refusal.ToString().Contains(TEXT("Train Command")));
	ExpectResult(*this, TEXT("Cold covers the snow pass"), Meets(PlanFor(EMeridianPowerPreset::Cold), SnowPass, Refusal), EMeridianReason::None);
	FMeridianPowerNeeds Tunnel;
	Tunnel.MinLighting = 2;
	ExpectResult(*this, TEXT("Cold is too dark for the tunnel"), Meets(PlanFor(EMeridianPowerPreset::Cold), Tunnel, Refusal), EMeridianReason::TrainPowerShort);
	ExpectResult(*this, TEXT("Survey lights the tunnel"), Meets(PlanFor(EMeridianPowerPreset::Survey), Tunnel, Refusal), EMeridianReason::None);
	TestTrue(TEXT("presets describe themselves"), Describe(EMeridianPowerPreset::Cold).ToString().Contains(TEXT("heat 3")));

	FMeridianTrainData Train;
	TestEqual(TEXT("no saved preset: Balanced"), GetPreset(Train), EMeridianPowerPreset::Balanced);
	SetPreset(Train, EMeridianPowerPreset::Workshop);
	TestEqual(TEXT("the preset is saved with the train"), GetPreset(Train), EMeridianPowerPreset::Workshop);
	Train.Resources.Add(TEXT("Power.Preset"), 99);
	TestEqual(TEXT("a corrupt value falls back to Balanced"), GetPreset(Train), EMeridianPowerPreset::Balanced);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianTrainCarriageTest, "Meridian.Train.CarriagesCoupleOnce", MERIDIAN_TEST_FLAGS)
bool FMeridianTrainCarriageTest::RunTest(const FString& Parameters)
{
	using namespace MeridianTest;
	FMeridianTrainData Train;
	TestFalse(TEXT("a new train is not unlocked"), Train.bUnlocked);
	ExpectResult(*this, TEXT("couple the engine"), MeridianTrain::InstallCarriage(Train, TEXT("Carriage.Engine")), EMeridianReason::None);
	TestTrue(TEXT("the first carriage unlocks the train"), Train.bUnlocked);
	ExpectResult(*this, TEXT("not twice"), MeridianTrain::InstallCarriage(Train, TEXT("Carriage.Engine")), EMeridianReason::TrainCarriageInstalled);
	ExpectResult(*this, TEXT("unknown carriages are refused"), MeridianTrain::InstallCarriage(Train, TEXT("Carriage.Ballroom")), EMeridianReason::TrainCarriageUnknown);
	ExpectResult(*this, TEXT("the field lab"), MeridianTrain::InstallCarriage(Train, TEXT("Carriage.FieldLab")), EMeridianReason::None);
	TestEqual(TEXT("two carriages"), Train.InstalledCarriageIds.Num(), 2);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
