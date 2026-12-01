#include "World/MeridianWorldStateTypes.h"

namespace
{
	FString TypeName(EMeridianStateType Type)
	{
		return StaticEnum<EMeridianStateType>()->GetNameStringByValue(static_cast<int64>(Type));
	}

	FMeridianResult FindTyped(const FMeridianWorldStateRegistry& Registry, FName Key, EMeridianStateType Expected,
		const FMeridianStateKeyDef*& OutDef)
	{
		OutDef = Registry.Find(Key);
		if (!OutDef)
		{
			return FMeridianResult::Fail(EMeridianReason::UnregisteredStateKey,
				FString::Printf(TEXT("World-state key '%s' is not registered"), *Key.ToString()));
		}
		if (OutDef->Type != Expected)
		{
			return FMeridianResult::Fail(EMeridianReason::StateTypeMismatch,
				FString::Printf(TEXT("Key '%s' is %s, not %s"), *Key.ToString(), *TypeName(OutDef->Type), *TypeName(Expected)));
		}
		return FMeridianResult::Ok();
	}
}

// ---------------------------------------------------------------------------------------------
// Registry

FMeridianResult FMeridianWorldStateRegistry::Register(const FMeridianStateKeyDef& Def)
{
	if (Def.Key.IsNone())
	{
		return FMeridianResult::Fail(EMeridianReason::InvalidArgument, TEXT("State key name is None"));
	}
	if (Keys.Contains(Def.Key))
	{
		return FMeridianResult::Fail(EMeridianReason::InvalidArgument,
			FString::Printf(TEXT("State key '%s' is already registered"), *Def.Key.ToString()));
	}
	if (Def.Description.IsEmpty())
	{
		return FMeridianResult::Fail(EMeridianReason::InvalidArgument,
			FString::Printf(TEXT("State key '%s' has no description"), *Def.Key.ToString()));
	}
	if (Def.Type == EMeridianStateType::Int && (Def.MinInt > Def.MaxInt || Def.DefaultInt < Def.MinInt || Def.DefaultInt > Def.MaxInt))
	{
		return FMeridianResult::Fail(EMeridianReason::InvalidArgument,
			FString::Printf(TEXT("Int key '%s' needs MinInt <= DefaultInt <= MaxInt"), *Def.Key.ToString()));
	}
	if (Def.Type == EMeridianStateType::Enum)
	{
		TSet<FName> Unique(Def.EnumValues);
		if (Def.EnumValues.Num() == 0 || Unique.Num() != Def.EnumValues.Num() || Unique.Contains(NAME_None))
		{
			return FMeridianResult::Fail(EMeridianReason::InvalidArgument,
				FString::Printf(TEXT("Enum key '%s' needs at least one unique, non-None value"), *Def.Key.ToString()));
		}
	}

	Keys.Add(Def.Key, Def);
	return FMeridianResult::Ok();
}

const FMeridianStateKeyDef* FMeridianWorldStateRegistry::Find(FName Key) const
{
	return Keys.Find(Key);
}

const FMeridianWorldStateRegistry& FMeridianWorldStateRegistry::Project()
{
	static const FMeridianWorldStateRegistry Registry = []()
	{
		FMeridianWorldStateRegistry R;

		// Keys are added when their chapter starts (ProjectBrief/DESIGN/Narrative/World_State_Matrix.md), each with
		// a description, save/migration notes in Docs/SAVE_SCHEMA.md and a test.
		auto RegisterBool = [&R](const TCHAR* Key, const TCHAR* Description)
		{
			FMeridianStateKeyDef Def;
			Def.Key = Key;
			Def.Type = EMeridianStateType::Bool;
			Def.DefaultBool = false;
			Def.Description = Description;
			const FMeridianResult Result = R.Register(Def);
			check(Result.IsOk());
		};
		RegisterBool(TEXT("Anchor_Echoes_Restored"), TEXT("Set by the World 1 finale. Visible consequence: the Archive wing opens in The Meridian."));
		RegisterBool(TEXT("Anchor_LastSignal_Restored"), TEXT("Set by the World 2 finale (2.4). Visible consequence: the Transit wing opens in The Meridian (more power and transit options)."));

		FMeridianStateKeyDef MemoryThread;
		MemoryThread.Key = TEXT("House_MemoryThread_Resolved");
		MemoryThread.Type = EMeridianStateType::Enum;
		MemoryThread.EnumValues = { TEXT("Unresolved"), TEXT("Resolved") }; // outcome variants: open question for the owner (decision 0007)
		MemoryThread.Description = TEXT("Set by the World 3 finale (3.4). Visible consequence: the Crew Quarters open and character/hub dialogue changes.");
		const FMeridianResult MemoryResult = R.Register(MemoryThread);
		check(MemoryResult.IsOk());

		FMeridianStateKeyDef Corridor;
		Corridor.Key = TEXT("WildEarth_Corridor_Status");
		Corridor.Type = EMeridianStateType::Enum;
		Corridor.EnumValues = { TEXT("Blocked"), TEXT("Restored") };
		Corridor.Description = TEXT("Set by the World 4 finale (4.4). Visible consequence: the migration corridor stays open and the Research Lab opens in The Meridian.");
		const FMeridianResult CorridorResult = R.Register(Corridor);
		check(CorridorResult.IsOk());

		FMeridianStateKeyDef Station;
		Station.Key = TEXT("DeepBlue_Station_Status");
		Station.Type = EMeridianStateType::Enum;
		Station.EnumValues = { TEXT("Silent"), TEXT("Restored") };
		Station.Description = TEXT("Set by the World 5 finale (5.4). Visible consequence: the Observation Ring opens in The Meridian (submersible and research services improve).");
		const FMeridianResult StationResult = R.Register(Station);
		check(StationResult.IsOk());

		FMeridianStateKeyDef Trust;
		Trust.Key = TEXT("Train_Crew_Trust");
		Trust.Type = EMeridianStateType::Int;
		Trust.DefaultInt = 3;
		Trust.MinInt = 0;
		Trust.MaxInt = 10;
		Trust.Description = TEXT("World 6 story: how far the passengers trust the crew (0-10). Visible consequence: passenger scenes and the support they offer.");
		const FMeridianResult TrustResult = R.Register(Trust);
		check(TrustResult.IsOk());

		FMeridianStateKeyDef Mastery;
		Mastery.Key = TEXT("Dreamwalker_RuleMastery");
		Mastery.Type = EMeridianStateType::Enum;
		Mastery.EnumValues = { TEXT("Unproven"), TEXT("Mastered") };
		Mastery.Description = TEXT("Set by the World 7 finale (7.4). Visible consequence: the Navigation Gallery opens in The Meridian and the final Convergence interaction becomes available.");
		const FMeridianResult MasteryResult = R.Register(Mastery);
		check(MasteryResult.IsOk());

		FMeridianStateKeyDef TrialBest;
		TrialBest.Key = TEXT("Dream_TrialBestTenths");
		TrialBest.Type = EMeridianStateType::Int;
		TrialBest.DefaultInt = 0;
		TrialBest.MinInt = 0;
		TrialBest.MaxInt = 100000;
		TrialBest.Description = TEXT("Optional (decision 0018 G4): the Turning Room trial's best time in tenths of a second (0 = not yet run). Visible consequence: shown when a trial is finished.");
		const FMeridianResult TrialBestResult = R.Register(TrialBest);
		check(TrialBestResult.IsOk());

		FMeridianStateKeyDef Convergence;
		Convergence.Key = TEXT("Convergence_Choice");
		Convergence.Type = EMeridianStateType::Enum;
		Convergence.EnumValues = { TEXT("Undecided"), TEXT("SeparatePaths"), TEXT("SharedThreshold"), TEXT("UnifiedControl") };
		Convergence.Description = TEXT("Set in the finale's Convergence decision. Visible consequence: selects the ending family, the epilogue and the hub's final shape.");
		const FMeridianResult ConvergenceResult = R.Register(Convergence);
		check(ConvergenceResult.IsOk());

		return R;
	}();
	return Registry;
}

// ---------------------------------------------------------------------------------------------
// Store

FMeridianResult FMeridianWorldStateStore::SetBool(const FMeridianWorldStateRegistry& Registry, FName Key, bool Value)
{
	const FMeridianStateKeyDef* Def = nullptr;
	FMeridianResult Result = FindTyped(Registry, Key, EMeridianStateType::Bool, Def);
	if (!Result.IsOk())
	{
		return Result;
	}
	FMeridianStateValue& Stored = Values.FindOrAdd(Key);
	Stored.Type = EMeridianStateType::Bool;
	Stored.BoolValue = Value;
	return FMeridianResult::Ok();
}

FMeridianResult FMeridianWorldStateStore::SetInt(const FMeridianWorldStateRegistry& Registry, FName Key, int32 Value)
{
	const FMeridianStateKeyDef* Def = nullptr;
	FMeridianResult Result = FindTyped(Registry, Key, EMeridianStateType::Int, Def);
	if (!Result.IsOk())
	{
		return Result;
	}
	if (Value < Def->MinInt || Value > Def->MaxInt)
	{
		return FMeridianResult::Fail(EMeridianReason::StateValueOutOfRange,
			FString::Printf(TEXT("Key '%s' value %d outside [%d, %d]"), *Key.ToString(), Value, Def->MinInt, Def->MaxInt));
	}
	FMeridianStateValue& Stored = Values.FindOrAdd(Key);
	Stored.Type = EMeridianStateType::Int;
	Stored.IntValue = Value;
	return FMeridianResult::Ok();
}

FMeridianResult FMeridianWorldStateStore::SetEnum(const FMeridianWorldStateRegistry& Registry, FName Key, FName Value)
{
	const FMeridianStateKeyDef* Def = nullptr;
	FMeridianResult Result = FindTyped(Registry, Key, EMeridianStateType::Enum, Def);
	if (!Result.IsOk())
	{
		return Result;
	}
	if (!Def->EnumValues.Contains(Value))
	{
		return FMeridianResult::Fail(EMeridianReason::StateValueOutOfRange,
			FString::Printf(TEXT("Key '%s' does not allow value '%s'"), *Key.ToString(), *Value.ToString()));
	}
	FMeridianStateValue& Stored = Values.FindOrAdd(Key);
	Stored.Type = EMeridianStateType::Enum;
	Stored.EnumValue = Value;
	return FMeridianResult::Ok();
}

FMeridianResult FMeridianWorldStateStore::Apply(const FMeridianWorldStateRegistry& Registry, const FMeridianStateEffect& Effect)
{
	switch (Effect.Type)
	{
	case EMeridianStateType::Bool:
		return SetBool(Registry, Effect.Key, Effect.BoolValue);
	case EMeridianStateType::Int:
		return SetInt(Registry, Effect.Key, Effect.IntValue);
	case EMeridianStateType::Enum:
		return SetEnum(Registry, Effect.Key, Effect.EnumValue);
	}
	return FMeridianResult::Fail(EMeridianReason::InvalidArgument, TEXT("unknown state effect type"));
}

FMeridianResult FMeridianWorldStateStore::GetBool(const FMeridianWorldStateRegistry& Registry, FName Key, bool& OutValue) const
{
	const FMeridianStateKeyDef* Def = nullptr;
	FMeridianResult Result = FindTyped(Registry, Key, EMeridianStateType::Bool, Def);
	if (Result.IsOk())
	{
		const FMeridianStateValue* Stored = Values.Find(Key);
		OutValue = Stored ? Stored->BoolValue : Def->DefaultBool;
	}
	return Result;
}

FMeridianResult FMeridianWorldStateStore::GetInt(const FMeridianWorldStateRegistry& Registry, FName Key, int32& OutValue) const
{
	const FMeridianStateKeyDef* Def = nullptr;
	FMeridianResult Result = FindTyped(Registry, Key, EMeridianStateType::Int, Def);
	if (Result.IsOk())
	{
		const FMeridianStateValue* Stored = Values.Find(Key);
		OutValue = Stored ? Stored->IntValue : Def->DefaultInt;
	}
	return Result;
}

FMeridianResult FMeridianWorldStateStore::GetEnum(const FMeridianWorldStateRegistry& Registry, FName Key, FName& OutValue) const
{
	const FMeridianStateKeyDef* Def = nullptr;
	FMeridianResult Result = FindTyped(Registry, Key, EMeridianStateType::Enum, Def);
	if (Result.IsOk())
	{
		const FMeridianStateValue* Stored = Values.Find(Key);
		OutValue = Stored ? Stored->EnumValue : Def->EnumValues[0];
	}
	return Result;
}

FMeridianResult FMeridianWorldStateStore::ValidateAgainst(const FMeridianWorldStateRegistry& Registry) const
{
	TArray<FString> Issues;
	for (const TPair<FName, FMeridianStateValue>& Pair : Values)
	{
		const FMeridianStateKeyDef* Def = Registry.Find(Pair.Key);
		if (!Def)
		{
			Issues.Add(FString::Printf(TEXT("unregistered key '%s'"), *Pair.Key.ToString()));
			continue;
		}
		if (Def->Type != Pair.Value.Type)
		{
			Issues.Add(FString::Printf(TEXT("key '%s' stored as %s, registered as %s"),
				*Pair.Key.ToString(), *TypeName(Pair.Value.Type), *TypeName(Def->Type)));
			continue;
		}
		if (Def->Type == EMeridianStateType::Int && (Pair.Value.IntValue < Def->MinInt || Pair.Value.IntValue > Def->MaxInt))
		{
			Issues.Add(FString::Printf(TEXT("key '%s' int value out of range"), *Pair.Key.ToString()));
		}
		if (Def->Type == EMeridianStateType::Enum && !Def->EnumValues.Contains(Pair.Value.EnumValue))
		{
			Issues.Add(FString::Printf(TEXT("key '%s' enum value '%s' not allowed"), *Pair.Key.ToString(), *Pair.Value.EnumValue.ToString()));
		}
	}

	if (Issues.Num() > 0)
	{
		return FMeridianResult::Fail(EMeridianReason::SaveValidationFailed, FString::Join(Issues, TEXT("; ")));
	}
	return FMeridianResult::Ok();
}
