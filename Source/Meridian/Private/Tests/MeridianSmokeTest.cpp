#include "Misc/AutomationTest.h"
#include "Modules/ModuleManager.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianSmokeModuleLoadedTest, "Meridian.Smoke.ModuleLoaded",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMeridianSmokeModuleLoadedTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("Meridian game module is loaded"), FModuleManager::Get().IsModuleLoaded(TEXT("Meridian")));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
