#include "Dive/MeridianDiveTypes.h"

namespace MeridianDive
{
	float DrainPerSecond(float DepthMetres, const FMeridianDiveParams& Params)
	{
		return 1.0f + FMath::Max(DepthMetres, 0.0f) * Params.DepthDrainPerMetre;
	}

	void Refill(FMeridianDiveState& State, const FMeridianDiveParams& Params)
	{
		State.OxygenSeconds = Params.MaxOxygenSeconds;
		State.SecondsTooDeep = 0.0f;
		State.bWarnedHalf = State.bWarnedLow = State.bWarnedCritical = State.bWarnedPressure = false;
	}

	float SecondsLeftAtDepth(const FMeridianDiveState& State, const FMeridianDiveParams& Params)
	{
		return State.OxygenSeconds / DrainPerSecond(State.DepthMetres, Params);
	}

	EMeridianDiveEvent Update(FMeridianDiveState& State, bool bUnderwater, float DepthMetres, bool bAtAirSource, float DeltaSeconds,
		const FMeridianDiveParams& Params)
	{
		const float Dt = FMath::Max(DeltaSeconds, 0.0f);
		State.bUnderwater = bUnderwater;
		State.DepthMetres = bUnderwater ? FMath::Max(DepthMetres, 0.0f) : 0.0f;

		if (!bUnderwater || bAtAirSource)
		{
			State.OxygenSeconds = FMath::Min(Params.MaxOxygenSeconds, State.OxygenSeconds + Params.RefillPerSecond * Dt);
			if (State.OxygenSeconds >= Params.MaxOxygenSeconds)
			{
				State.bWarnedHalf = State.bWarnedLow = State.bWarnedCritical = false; // warnings re-arm on full air
			}
		}
		else
		{
			State.OxygenSeconds = FMath::Max(0.0f, State.OxygenSeconds - DrainPerSecond(State.DepthMetres, Params) * Dt);
		}

		// Pressure first: it is the more urgent message.
		if (State.DepthMetres > Params.SafeDepthMetres)
		{
			State.SecondsTooDeep += Dt;
			if (State.SecondsTooDeep >= Params.PressureGraceSeconds)
			{
				return EMeridianDiveEvent::PressureAscent;
			}
			if (!State.bWarnedPressure)
			{
				State.bWarnedPressure = true;
				return EMeridianDiveEvent::PressureWarning;
			}
		}
		else
		{
			State.SecondsTooDeep = 0.0f;
			State.bWarnedPressure = false;
		}

		if (!bUnderwater)
		{
			return EMeridianDiveEvent::None;
		}
		const float Fraction = State.OxygenSeconds / Params.MaxOxygenSeconds;
		if (State.OxygenSeconds <= 0.0f)
		{
			return EMeridianDiveEvent::OxygenOut;
		}
		if (Fraction <= 0.1f && !State.bWarnedCritical)
		{
			State.bWarnedCritical = State.bWarnedLow = State.bWarnedHalf = true;
			return EMeridianDiveEvent::OxygenCritical;
		}
		if (Fraction <= 0.25f && !State.bWarnedLow)
		{
			State.bWarnedLow = State.bWarnedHalf = true;
			return EMeridianDiveEvent::OxygenLow;
		}
		if (Fraction <= 0.5f && !State.bWarnedHalf)
		{
			State.bWarnedHalf = true;
			return EMeridianDiveEvent::OxygenHalf;
		}
		return EMeridianDiveEvent::None;
	}
}
