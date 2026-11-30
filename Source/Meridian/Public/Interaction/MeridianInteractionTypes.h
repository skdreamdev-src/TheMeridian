#pragma once

#include "CoreMinimal.h"
#include "MeridianInteractionTypes.generated.h"

UENUM(BlueprintType)
enum class EMeridianInteractionKind : uint8
{
	Press,
	Hold
};

/**
 * What the prompt UI shows. The input glyph is resolved from the player's actual binding at display
 * time (UI/UX brief: never hardcode "E" or "A").
 */
USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianInteractionPrompt
{
	GENERATED_BODY()

	/** Verb, e.g. "Inspect", "Activate". */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	FText ActionText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	FText TargetName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	EMeridianInteractionKind Kind = EMeridianInteractionKind::Press;

	/** Hold duration; ignored for Press. The accessibility Hold/Toggle setting may convert holds to toggles. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction", meta = (ClampMin = "0.0"))
	float HoldSeconds = 0.0f;
};

/** Tuning for target selection. */
USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianInteractionRules
{
	GENERATED_BODY()

	/** cm */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction", meta = (ClampMin = "0.0"))
	float MaxDistance = 250.0f;

	/** Minimum dot(view forward, direction to target); 0.5 ~= within 60 degrees of view centre. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction", meta = (ClampMin = "-1.0", ClampMax = "1.0"))
	float MinViewDot = 0.5f;

	/** A new target must beat the current one's view dot by this margin to take focus (prevents flicker). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SwitchDotMargin = 0.05f;
};

/** Geometry/eligibility facts about one potential target, gathered by the interaction component. */
struct MERIDIAN_API FMeridianInteractionCandidate
{
	float Distance = 0.0f;
	float ViewDot = 0.0f;
	bool bHasLineOfSight = false;
	bool bCanInteract = false;
	int32 Priority = 0;
};

/**
 * Stable target selection rule (ProjectBrief/DESIGN/02_Core_Gameplay_Systems.md §2):
 *  1. Eligible = can interact, in line of sight, within MaxDistance, ViewDot >= MinViewDot.
 *  2. Best = highest Priority, then most central (ViewDot), then nearest, then lowest index.
 *  3. Hysteresis: keep the current target if still eligible, unless the best candidate has a
 *     higher Priority or beats its ViewDot by more than SwitchDotMargin.
 */
namespace MeridianInteraction
{
	MERIDIAN_API bool IsEligible(const FMeridianInteractionCandidate& Candidate, const FMeridianInteractionRules& Rules);

	/** Returns the selected index or INDEX_NONE. CurrentIndex = currently focused candidate or INDEX_NONE. */
	MERIDIAN_API int32 SelectTarget(const TArray<FMeridianInteractionCandidate>& Candidates,
		const FMeridianInteractionRules& Rules, int32 CurrentIndex);
}
