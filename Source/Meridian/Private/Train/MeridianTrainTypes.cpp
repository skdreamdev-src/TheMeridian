#include "Train/MeridianTrainTypes.h"
#include "Save/MeridianSaveTypes.h"

namespace MeridianTrain
{
	namespace
	{
		const FName PresetKey(TEXT("Power.Preset"));
		constexpr int32 PresetCount = 5;
	}

	FMeridianPowerPlan PlanFor(EMeridianPowerPreset Preset)
	{
		FMeridianPowerPlan Plan;
		switch (Preset)
		{
		case EMeridianPowerPreset::Balanced: Plan.Propulsion = 2; Plan.Lighting = 1; Plan.Heating = 2; Plan.Workshop = 1; break;
		case EMeridianPowerPreset::Survey:   Plan.Propulsion = 2; Plan.Lighting = 3; Plan.Heating = 1; Plan.Workshop = 0; break;
		case EMeridianPowerPreset::Cold:     Plan.Propulsion = 2; Plan.Lighting = 1; Plan.Heating = 3; Plan.Workshop = 0; break;
		case EMeridianPowerPreset::Workshop: Plan.Propulsion = 1; Plan.Lighting = 1; Plan.Heating = 1; Plan.Workshop = 3; break;
		case EMeridianPowerPreset::Speed:    Plan.Propulsion = 4; Plan.Lighting = 1; Plan.Heating = 1; Plan.Workshop = 0; break;
		}
		return Plan;
	}

	int32 Total(const FMeridianPowerPlan& Plan)
	{
		return Plan.Propulsion + Plan.Lighting + Plan.Heating + Plan.Workshop;
	}

	EMeridianPowerPreset Next(EMeridianPowerPreset Preset)
	{
		return static_cast<EMeridianPowerPreset>((static_cast<int32>(Preset) + 1) % PresetCount);
	}

	FText Describe(EMeridianPowerPreset Preset)
	{
		const FMeridianPowerPlan Plan = PlanFor(Preset);
		const FText Name = StaticEnum<EMeridianPowerPreset>()->GetDisplayNameTextByValue(static_cast<int64>(Preset));
		return FText::Format(NSLOCTEXT("Meridian", "PowerPlan", "Power: {0} (propulsion {1}, light {2}, heat {3}, workshop {4})"), Name,
			FText::AsNumber(Plan.Propulsion), FText::AsNumber(Plan.Lighting), FText::AsNumber(Plan.Heating), FText::AsNumber(Plan.Workshop));
	}

	FMeridianResult Meets(const FMeridianPowerPlan& Plan, const FMeridianPowerNeeds& Needs, FText& OutRefusal)
	{
		struct FCheck { int32 Have; int32 Need; FText What; };
		const FCheck Checks[] = {
			{ Plan.Heating, Needs.MinHeating, NSLOCTEXT("Meridian", "NeedHeat", "heat") },
			{ Plan.Lighting, Needs.MinLighting, NSLOCTEXT("Meridian", "NeedLight", "light") },
			{ Plan.Propulsion, Needs.MinPropulsion, NSLOCTEXT("Meridian", "NeedPropulsion", "propulsion") },
			{ Plan.Workshop, Needs.MinWorkshop, NSLOCTEXT("Meridian", "NeedWorkshop", "workshop power") } };
		for (const FCheck& Check : Checks)
		{
			if (Check.Have < Check.Need)
			{
				OutRefusal = FText::Format(NSLOCTEXT("Meridian", "PowerShort", "{0} needs {1} {2} (the plan gives {3}). Change the power plan with Train Command [Ability]."),
					Needs.Purpose.IsEmpty() ? NSLOCTEXT("Meridian", "ThisJob", "This") : Needs.Purpose, FText::AsNumber(Check.Need), Check.What, FText::AsNumber(Check.Have));
				return FMeridianResult::Fail(EMeridianReason::TrainPowerShort, OutRefusal.ToString());
			}
		}
		return FMeridianResult::Ok();
	}

	EMeridianPowerPreset GetPreset(const FMeridianTrainData& Train)
	{
		const int32* Value = Train.Resources.Find(PresetKey);
		return Value && *Value >= 0 && *Value < PresetCount ? static_cast<EMeridianPowerPreset>(*Value) : EMeridianPowerPreset::Balanced;
	}

	void SetPreset(FMeridianTrainData& Train, EMeridianPowerPreset Preset)
	{
		Train.Resources.Add(PresetKey, static_cast<int32>(Preset));
	}

	const TArray<FName>& KnownCarriages()
	{
		static const TArray<FName> Carriages = { TEXT("Carriage.Engine"), TEXT("Carriage.Passenger"), TEXT("Carriage.Workshop"),
			TEXT("Carriage.Cargo"), TEXT("Carriage.FieldLab") };
		return Carriages;
	}

	FMeridianResult InstallCarriage(FMeridianTrainData& Train, FName CarriageId)
	{
		if (!KnownCarriages().Contains(CarriageId))
		{
			return FMeridianResult::Fail(EMeridianReason::TrainCarriageUnknown, CarriageId.ToString());
		}
		if (Train.InstalledCarriageIds.Contains(CarriageId))
		{
			return FMeridianResult::Fail(EMeridianReason::TrainCarriageInstalled, CarriageId.ToString());
		}
		Train.InstalledCarriageIds.Add(CarriageId);
		Train.bUnlocked = true;
		return FMeridianResult::Ok();
	}
}
