#pragma once

#include "CoreMinimal.h"
#include "MeridianDiveTypes.generated.h"

/**
 * Diving rules (ProjectBrief/DESIGN/Worlds/05_Project_Deep_Blue.md "Survival and vehicle systems"): oxygen is a
 * clear, bounded resource with conservative warnings and safe refill points; pressure limits are introduced
 * before the first dangerous dive; failure recovers the diver rather than deleting progress.
 */
UENUM(BlueprintType)
enum class EMeridianDiveEvent : uint8
{
	None,
	OxygenHalf,
	OxygenLow,
	OxygenCritical,
	OxygenOut,
	PressureWarning,
	PressureAscent
};

USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianDiveParams
{
	GENERATED_BODY()

	/** Seconds of air at the surface rate. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dive", meta = (ClampMin = "10"))
	float MaxOxygenSeconds = 120.0f;

	/** Extra consumption per metre of depth (0.025 = 1.5x at 20 m). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dive", meta = (ClampMin = "0"))
	float DepthDrainPerMetre = 0.025f;

	/** Suit rating. Deeper than this starts the pressure warning. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dive", meta = (ClampMin = "1"))
	float SafeDepthMetres = 40.0f;

	/** Seconds below the rating before the suit forces an emergency ascent. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dive", meta = (ClampMin = "0"))
	float PressureGraceSeconds = 4.0f;

	/** Air refilled per second at an air station or the surface. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dive", meta = (ClampMin = "1"))
	float RefillPerSecond = 40.0f;
};

USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianDiveState
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Dive")
	float OxygenSeconds = 120.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Dive")
	float DepthMetres = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Dive")
	bool bUnderwater = false;

	/** Seconds spent below the suit rating. */
	float SecondsTooDeep = 0.0f;

	/** Warnings already given on this dive (each once, until air is refilled). */
	bool bWarnedHalf = false;
	bool bWarnedLow = false;
	bool bWarnedCritical = false;
	bool bWarnedPressure = false;
};

namespace MeridianDive
{
	/** Air used per second at Depth. */
	MERIDIAN_API float DrainPerSecond(float DepthMetres, const FMeridianDiveParams& Params);

	/**
	 * Advances the dive. Underwater, air drains (faster deeper); at the surface or at an air station it refills.
	 * Returns the most important event of this step: oxygen warnings at 50 / 25 / 10 % (each once per dive),
	 * OxygenOut at 0, PressureWarning on going below the rating, PressureAscent after the grace period.
	 * The caller recovers the diver on OxygenOut and PressureAscent (then calls Refill).
	 */
	MERIDIAN_API EMeridianDiveEvent Update(FMeridianDiveState& State, bool bUnderwater, float DepthMetres, bool bAtAirSource, float DeltaSeconds,
		const FMeridianDiveParams& Params);

	/** Full air, warnings re-armed (after a refill or a recovery). */
	MERIDIAN_API void Refill(FMeridianDiveState& State, const FMeridianDiveParams& Params);

	/** Seconds of air left at the current depth (for the HUD: "about 40 s at this depth"). */
	MERIDIAN_API float SecondsLeftAtDepth(const FMeridianDiveState& State, const FMeridianDiveParams& Params);
}
