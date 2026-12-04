#include "Tests/MeridianTestHelpers.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Dev/MeridianAssetAudit.h"

/** Asset validation (decision 0023): the rules themselves, then the whole project against them. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianAssetAuditRulesTest, "Meridian.Content.AssetAuditRules", MERIDIAN_TEST_FLAGS)
bool FMeridianAssetAuditRulesTest::RunTest(const FString& Parameters)
{
	using namespace MeridianAssetAudit;
	TestEqual(TEXT("maps"), ExpectedPrefix(TEXT("/Script/Engine.World"), false), FString(TEXT("L_")));
	TestEqual(TEXT("static meshes"), ExpectedPrefix(TEXT("/Script/Engine.StaticMesh"), false), FString(TEXT("SM_")));
	TestEqual(TEXT("material instances"), ExpectedPrefix(TEXT("/Script/Engine.MaterialInstanceConstant"), false), FString(TEXT("MI_")));
	TestEqual(TEXT("sound waves"), ExpectedPrefix(TEXT("/Script/Engine.SoundWave"), false), FString(TEXT("SW_")));
	TestEqual(TEXT("data assets of any class"), ExpectedPrefix(TEXT("/Script/Meridian.MeridianQuestDefinition"), true), FString(TEXT("DA_")));
	TestEqual(TEXT("no rule for an unknown class"), ExpectedPrefix(TEXT("/Script/Some.Thing"), false), FString());

	TestTrue(TEXT("colour: sRGB"), TextureProblem(TEXT("T_Vase_BC"), true, false).IsEmpty());
	TestFalse(TEXT("colour stored linear is wrong"), TextureProblem(TEXT("T_Vase_BC"), false, false).IsEmpty());
	TestTrue(TEXT("normal map"), TextureProblem(TEXT("T_Vase_N"), false, true).IsEmpty());
	TestFalse(TEXT("a normal map without normal compression is wrong"), TextureProblem(TEXT("T_Vase_N"), false, false).IsEmpty());
	TestTrue(TEXT("roughness: linear"), TextureProblem(TEXT("T_Vase_R"), false, false).IsEmpty());
	TestFalse(TEXT("roughness in sRGB is wrong"), TextureProblem(TEXT("T_Vase_R"), true, false).IsEmpty());
	TestFalse(TEXT("no suffix"), TextureProblem(TEXT("T_Vase"), true, false).IsEmpty());
	TestFalse(TEXT("unknown suffix"), TextureProblem(TEXT("T_Vase_Q"), true, false).IsEmpty());

	const TArray<FString> Fields = ParseCsvLine(TEXT("ID-1,\"Name, with comma\",\"say \"\"hi\"\"\",,last"));
	if (TestEqual(TEXT("five fields"), Fields.Num(), 5))
	{
		TestEqual(TEXT("quoted comma"), Fields[1], FString(TEXT("Name, with comma")));
		TestEqual(TEXT("doubled quote"), Fields[2], FString(TEXT("say \"hi\"")));
		TestEqual(TEXT("empty field"), Fields[3], FString());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianAssetAuditProjectTest, "Meridian.Content.AssetAudit", MERIDIAN_TEST_FLAGS)
bool FMeridianAssetAuditProjectTest::RunTest(const FString& Parameters)
{
	const FMeridianAssetAudit Audit = MeridianAssetAudit::Run();
	for (const FMeridianAssetFinding& Finding : Audit.Errors)
	{
		AddError(FString::Printf(TEXT("%s: %s"), *Finding.Asset, *Finding.Problem));
	}
	TestTrue(TEXT("the project has assets to audit"), Audit.AssetCount > 100);
	TestTrue(TEXT("maps"), Audit.CountByKind.FindRef(TEXT("Map")) >= 10);
	TestTrue(TEXT("sounds"), Audit.CountByKind.FindRef(TEXT("Sound")) >= 40);
	TestTrue(TEXT("static meshes"), Audit.CountByKind.FindRef(TEXT("Static mesh")) >= 3);
	TestTrue(TEXT("data assets"), Audit.CountByKind.FindRef(TEXT("Data asset")) >= 90);
	TestTrue(TEXT("a row per asset"), Audit.Rows.Num() == Audit.AssetCount);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
