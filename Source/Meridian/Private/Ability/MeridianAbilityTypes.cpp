#include "Ability/MeridianAbilityTypes.h"
#include "Ability/MeridianAbilityDefinition.h"

namespace MeridianAbility
{
	FMeridianAbilityRuntime MakeInitial(const UMeridianAbilityDefinition& Def)
	{
		FMeridianAbilityRuntime Runtime;
		Runtime.Charges = Def.MaxCharges;
		return Runtime;
	}

	bool Update(FMeridianAbilityRuntime& Runtime, const UMeridianAbilityDefinition& Def, double Now)
	{
		// Regain charges one at a time; each returned charge starts the next recharge from its own due time.
		while (Def.MaxCharges > 0 && Runtime.Charges < Def.MaxCharges && Runtime.NextChargeTime > 0.0 && Now >= Runtime.NextChargeTime)
		{
			++Runtime.Charges;
			Runtime.NextChargeTime = Runtime.Charges < Def.MaxCharges ? Runtime.NextChargeTime + Def.ChargeRechargeSeconds : 0.0;
		}

		if (Runtime.bActive && Def.Activation == EMeridianAbilityActivation::Timed && Now >= Runtime.ActiveEndTime)
		{
			Runtime.bActive = false;
			return true;
		}
		return false;
	}

	FMeridianResult CanActivate(const FMeridianAbilityRuntime& Runtime, const UMeridianAbilityDefinition& Def,
		double Now, const FMeridianAbilityContext& Context)
	{
		FMeridianAbilityRuntime Current = Runtime;
		Update(Current, Def, Now);

		const FString Id = Def.AbilityId.ToString();
		if (!Context.bUnlocked)
		{
			return FMeridianResult::Fail(EMeridianReason::AbilityLocked, Id);
		}
		if (!Def.UsableInWorlds.HasTagExact(Context.CurrentWorldId))
		{
			return FMeridianResult::Fail(EMeridianReason::AbilityNotUsableInWorld,
				FString::Printf(TEXT("%s is not authored for %s"), *Id, *Context.CurrentWorldId.ToString()));
		}
		if (Current.bActive)
		{
			return FMeridianResult::Fail(EMeridianReason::AbilityAlreadyActive, Id);
		}
		if (Now < Current.CooldownEndTime)
		{
			return FMeridianResult::Fail(EMeridianReason::AbilityOnCooldown,
				FString::Printf(TEXT("%s: %.2fs remaining"), *Id, Current.CooldownEndTime - Now));
		}
		if (Def.MaxCharges > 0 && Current.Charges <= 0)
		{
			return FMeridianResult::Fail(EMeridianReason::AbilityNoCharges, Id);
		}
		if (Def.bRequiresTarget)
		{
			if (!Context.bHasTarget)
			{
				return FMeridianResult::Fail(EMeridianReason::AbilityTargetRequired, Id);
			}
			if (!Context.TargetTags.HasAllExact(Def.RequiredTargetTags))
			{
				return FMeridianResult::Fail(EMeridianReason::AbilityInvalidTarget,
					FString::Printf(TEXT("%s needs a target with %s"), *Id, *Def.RequiredTargetTags.ToStringSimple()));
			}
		}
		return FMeridianResult::Ok();
	}

	FMeridianResult Activate(FMeridianAbilityRuntime& Runtime, const UMeridianAbilityDefinition& Def,
		double Now, const FMeridianAbilityContext& Context)
	{
		Update(Runtime, Def, Now);
		const FMeridianResult Check = CanActivate(Runtime, Def, Now, Context);
		if (!Check.IsOk())
		{
			return Check;
		}

		if (Def.MaxCharges > 0)
		{
			--Runtime.Charges;
			if (Runtime.NextChargeTime <= 0.0 && Def.ChargeRechargeSeconds > 0.0f)
			{
				Runtime.NextChargeTime = Now + Def.ChargeRechargeSeconds;
			}
		}
		Runtime.CooldownEndTime = Now + Def.CooldownSeconds;

		switch (Def.Activation)
		{
		case EMeridianAbilityActivation::Timed:
			Runtime.bActive = true;
			Runtime.ActiveEndTime = Now + Def.ActiveDurationSeconds;
			break;
		case EMeridianAbilityActivation::Toggle:
			Runtime.bActive = true;
			break;
		case EMeridianAbilityActivation::Instant:
			break;
		}
		return FMeridianResult::Ok();
	}

	FMeridianResult Cancel(FMeridianAbilityRuntime& Runtime, const UMeridianAbilityDefinition& Def, double Now)
	{
		Update(Runtime, Def, Now);
		if (!Runtime.bActive)
		{
			return FMeridianResult::Fail(EMeridianReason::AbilityNotActive, Def.AbilityId.ToString());
		}
		Runtime.bActive = false;
		Runtime.ActiveEndTime = 0.0;
		return FMeridianResult::Ok();
	}

	void RestoreCharges(FMeridianAbilityRuntime& Runtime, const UMeridianAbilityDefinition& Def)
	{
		Runtime.Charges = Def.MaxCharges;
		Runtime.NextChargeTime = 0.0;
	}

	double GetCooldownRemaining(const FMeridianAbilityRuntime& Runtime, double Now)
	{
		return FMath::Max(0.0, Runtime.CooldownEndTime - Now);
	}
}
