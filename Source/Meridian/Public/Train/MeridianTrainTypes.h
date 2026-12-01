#pragma once

#include "CoreMinimal.h"
#include "Core/MeridianResult.h"
#include "MeridianTrainTypes.generated.h"

struct FMeridianTrainData;

/**
 * Train Command (ProjectBrief/DESIGN/Worlds/06_The_Last_Train_Home.md): power distribution trades speed,
 * lighting, heating and workshop capacity. Approachable on purpose: five named presets within a fixed budget,
 * and each journey or job states what it needs in words. The chosen preset is saved with the train.
 */
UENUM(BlueprintType)
enum class EMeridianPowerPreset : uint8
{
	Balanced,
	Survey,
	Cold,
	Workshop,
	Speed
};

USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianPowerPlan
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Train") int32 Propulsion = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Train") int32 Lighting = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Train") int32 Heating = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Train") int32 Workshop = 0;
};

/** What a journey or a job needs from the power plan, and why (for the refusal sentence). */
USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianPowerNeeds
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Train") int32 MinPropulsion = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Train") int32 MinLighting = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Train") int32 MinHeating = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Train") int32 MinWorkshop = 0;

	/** "the snow pass", "the long tunnel", "coupling a carriage". */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Train") FText Purpose;
};

namespace MeridianTrain
{
	constexpr int32 PowerBudget = 6;

	MERIDIAN_API FMeridianPowerPlan PlanFor(EMeridianPowerPreset Preset);
	MERIDIAN_API int32 Total(const FMeridianPowerPlan& Plan);
	MERIDIAN_API EMeridianPowerPreset Next(EMeridianPowerPreset Preset);

	/** "Cold: propulsion 2, light 1, heat 3, workshop 0". */
	MERIDIAN_API FText Describe(EMeridianPowerPreset Preset);

	/** Whether Plan covers Needs; OutRefusal names the first shortfall and the purpose ("The snow pass needs heat 2 (the plan gives 1)."). */
	MERIDIAN_API FMeridianResult Meets(const FMeridianPowerPlan& Plan, const FMeridianPowerNeeds& Needs, FText& OutRefusal);

	/** The saved preset (Resources["Power.Preset"]); Balanced when unset or invalid. */
	MERIDIAN_API EMeridianPowerPreset GetPreset(const FMeridianTrainData& Train);
	MERIDIAN_API void SetPreset(FMeridianTrainData& Train, EMeridianPowerPreset Preset);

	/** The carriages the train can carry (06 "Carriage design"). */
	MERIDIAN_API const TArray<FName>& KnownCarriages();

	/** Couples a carriage: known IDs only, once each; the train counts as unlocked from its first carriage. */
	MERIDIAN_API FMeridianResult InstallCarriage(FMeridianTrainData& Train, FName CarriageId);
}
