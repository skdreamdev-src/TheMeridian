#pragma once

#include "CoreMinimal.h"
#include "Core/MeridianResult.h"
#include "MeridianDreamTypes.generated.h"

/**
 * Dream Rules (ProjectBrief/DESIGN/Worlds/07_Dreamwalker.md): a small set of precise, learnable rules that hold
 * only inside authored rule fields. A field holds at most two rules: gravity orientation and time state.
 *  - Gravity turns only from a stable anchor (a gold ring). The player falls to the anchor's twin and loose
 *    dream matter falls with them.
 *  - Time turns only at a time lens. Matter that belongs to the other age appears or fades; the player stays.
 *  - A change is refused when it would put solid matter into the player's space, take away the ground under
 *    their feet, or land them inside something. So geometry changes never create collision traps.
 *  - A stabilised field no longer bends. Field states are not saved: every field is at rest on arrival, and a
 *    reset stone restores it at any time, so no puzzle can be left unsolvable.
 */
UENUM(BlueprintType)
enum class EMeridianDreamRule : uint8
{
	Gravity,
	Time
};

UENUM(BlueprintType)
enum class EMeridianDreamGravity : uint8
{
	Down,
	Up
};

UENUM(BlueprintType)
enum class EMeridianDreamTime : uint8
{
	Present,
	Past
};

/** One rule field: which rules it holds, its resting state and its current state. */
USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianDreamFieldState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dream") bool bHoldsGravity = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dream") bool bHoldsTime = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dream") EMeridianDreamGravity RestingGravity = EMeridianDreamGravity::Down;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dream") EMeridianDreamTime RestingTime = EMeridianDreamTime::Present;

	UPROPERTY(BlueprintReadOnly, Category = "Dream") EMeridianDreamGravity Gravity = EMeridianDreamGravity::Down;
	UPROPERTY(BlueprintReadOnly, Category = "Dream") EMeridianDreamTime Time = EMeridianDreamTime::Present;

	/** The local rule is restored: the field no longer bends. */
	UPROPERTY(BlueprintReadOnly, Category = "Dream") bool bStabilized = false;
};

/** Where a piece of dream matter rests, and whether it exists, in each field state. Locations are box centres. */
USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianDreamMatterRule
{
	GENERATED_BODY()

	/** Falls with the field's gravity between DownLocation and UpLocation; otherwise it always rests at DownLocation. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dream") bool bFollowsGravity = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dream") FVector DownLocation = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dream") FVector UpLocation = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dream") bool bExistsInPresent = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dream") bool bExistsInPast = true;

	/** Half size of the solid box, cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dream") FVector Extent = FVector(50.0f);
};

namespace MeridianDream
{
	/** A field never holds more than two rules at once (07: "limit simultaneous changes to one or two active rules"). */
	constexpr int32 MaxRulesPerField = 2;

	MERIDIAN_API bool Holds(const FMeridianDreamFieldState& Field, EMeridianDreamRule Rule);

	/** Whether Rule may be turned in Field. OutRefusal says why not, e.g. "This field is at rest..." or "This field holds only gravity.". */
	MERIDIAN_API FMeridianResult CanTurn(const FMeridianDreamFieldState& Field, EMeridianDreamRule Rule, FText& OutRefusal);

	/** Flips Rule (Down <-> Up, Present <-> Past). Callers check CanTurn first. */
	MERIDIAN_API void Turn(FMeridianDreamFieldState& Field, EMeridianDreamRule Rule);

	/** Back to the resting state; the field can bend again. */
	MERIDIAN_API void Reset(FMeridianDreamFieldState& Field);

	/** Rules currently turned away from rest (0..MaxRulesPerField). */
	MERIDIAN_API int32 AlteredRules(const FMeridianDreamFieldState& Field);

	/** "Gravity: up. Time: the past." (only the rules the field holds). */
	MERIDIAN_API FText Describe(const FMeridianDreamFieldState& Field);

	MERIDIAN_API bool Exists(const FMeridianDreamMatterRule& Matter, const FMeridianDreamFieldState& Field);
	MERIDIAN_API FVector LocationOf(const FMeridianDreamMatterRule& Matter, const FMeridianDreamFieldState& Field);

	/** The matter's solid box in Field's state; an invalid box when it does not exist then. */
	MERIDIAN_API FBox SolidBox(const FMeridianDreamMatterRule& Matter, const FMeridianDreamFieldState& Field);

	/** The space a standing player occupies at capsule centre Location (the box starts just above the feet). */
	MERIDIAN_API FBox PlayerBox(const FVector& Location, float Radius = 42.0f, float HalfHeight = 96.0f);

	enum class EUnsafe : uint8
	{
		None,
		/** Solid matter would appear in the player's space. */
		FillsPlayerSpace,
		/** The matter the player stands on would fade or move away. */
		RemovesGround,
		/** A gravity turn would land the player inside solid matter. */
		LandingBlocked
	};

	/**
	 * Geometry safety for a change from Before to After. PlayerBefore and PlayerAfter are the player's boxes before
	 * and after the change; they differ when a gravity turn carries the player to the twin anchor.
	 * bOtherGroundUnderFeet: fixed ground also supports the player, so matter leaving from under them is harmless.
	 * Returns the first problem found and the index of the matter causing it.
	 */
	MERIDIAN_API EUnsafe CheckChange(const TArray<FMeridianDreamMatterRule>& Matter, const FMeridianDreamFieldState& Before,
		const FMeridianDreamFieldState& After, const FBox& PlayerBefore, const FBox& PlayerAfter, bool bOtherGroundUnderFeet,
		int32& OutMatterIndex);
}
