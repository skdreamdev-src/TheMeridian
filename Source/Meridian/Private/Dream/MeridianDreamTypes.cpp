#include "Dream/MeridianDreamTypes.h"

namespace MeridianDream
{
	namespace
	{
		/** The strip just under the player's feet: whatever overlaps it is what they stand on. */
		FBox FeetProbe(const FBox& Player)
		{
			return FBox(FVector(Player.Min.X, Player.Min.Y, Player.Min.Z - 30.0f), FVector(Player.Max.X, Player.Max.Y, Player.Min.Z));
		}

		bool Overlaps(const FBox& A, const FBox& B)
		{
			return A.IsValid && B.IsValid && A.Intersect(B);
		}
	}

	bool Holds(const FMeridianDreamFieldState& Field, EMeridianDreamRule Rule)
	{
		return Rule == EMeridianDreamRule::Gravity ? Field.bHoldsGravity : Field.bHoldsTime;
	}

	FMeridianResult CanTurn(const FMeridianDreamFieldState& Field, EMeridianDreamRule Rule, FText& OutRefusal)
	{
		if (Field.bStabilized)
		{
			OutRefusal = NSLOCTEXT("Meridian", "DreamAtRest", "This field is at rest now. Its rule no longer bends.");
			return FMeridianResult::Fail(EMeridianReason::DreamFieldAtRest);
		}
		if (!Holds(Field, Rule))
		{
			OutRefusal = Rule == EMeridianDreamRule::Gravity
				? NSLOCTEXT("Meridian", "DreamOnlyTime", "This field holds only time. Gravity will not turn here.")
				: NSLOCTEXT("Meridian", "DreamOnlyGravity", "This field holds only gravity. Time will not turn here.");
			return FMeridianResult::Fail(EMeridianReason::DreamRuleNotHeld);
		}
		return FMeridianResult::Ok();
	}

	void Turn(FMeridianDreamFieldState& Field, EMeridianDreamRule Rule)
	{
		if (Rule == EMeridianDreamRule::Gravity)
		{
			Field.Gravity = Field.Gravity == EMeridianDreamGravity::Down ? EMeridianDreamGravity::Up : EMeridianDreamGravity::Down;
		}
		else
		{
			Field.Time = Field.Time == EMeridianDreamTime::Present ? EMeridianDreamTime::Past : EMeridianDreamTime::Present;
		}
	}

	void Reset(FMeridianDreamFieldState& Field)
	{
		Field.Gravity = Field.RestingGravity;
		Field.Time = Field.RestingTime;
		Field.bStabilized = false;
	}

	int32 AlteredRules(const FMeridianDreamFieldState& Field)
	{
		return (Field.bHoldsGravity && Field.Gravity != Field.RestingGravity ? 1 : 0) + (Field.bHoldsTime && Field.Time != Field.RestingTime ? 1 : 0);
	}

	FText Describe(const FMeridianDreamFieldState& Field)
	{
		const FText GravityText = Field.Gravity == EMeridianDreamGravity::Up ? NSLOCTEXT("Meridian", "GravityUp", "Gravity: up.")
			: NSLOCTEXT("Meridian", "GravityDown", "Gravity: down.");
		const FText TimeText = Field.Time == EMeridianDreamTime::Past ? NSLOCTEXT("Meridian", "TimePast", "Time: the past.")
			: NSLOCTEXT("Meridian", "TimePresent", "Time: the present.");
		if (Field.bHoldsGravity && Field.bHoldsTime)
		{
			return FText::Format(NSLOCTEXT("Meridian", "DreamBoth", "{0} {1}"), GravityText, TimeText);
		}
		return Field.bHoldsTime ? TimeText : GravityText;
	}

	bool Exists(const FMeridianDreamMatterRule& Matter, const FMeridianDreamFieldState& Field)
	{
		return Field.Time == EMeridianDreamTime::Past ? Matter.bExistsInPast : Matter.bExistsInPresent;
	}

	FVector LocationOf(const FMeridianDreamMatterRule& Matter, const FMeridianDreamFieldState& Field)
	{
		return Matter.bFollowsGravity && Field.Gravity == EMeridianDreamGravity::Up ? Matter.UpLocation : Matter.DownLocation;
	}

	FBox SolidBox(const FMeridianDreamMatterRule& Matter, const FMeridianDreamFieldState& Field)
	{
		if (!Exists(Matter, Field))
		{
			return FBox(ForceInit);
		}
		const FVector Centre = LocationOf(Matter, Field);
		return FBox(Centre - Matter.Extent, Centre + Matter.Extent);
	}

	FBox PlayerBox(const FVector& Location, float Radius, float HalfHeight)
	{
		// Start 5 cm above the feet so standing on a surface does not count as being inside it.
		return FBox(FVector(Location.X - Radius, Location.Y - Radius, Location.Z - HalfHeight + 5.0f),
			FVector(Location.X + Radius, Location.Y + Radius, Location.Z + HalfHeight));
	}

	EUnsafe CheckChange(const TArray<FMeridianDreamMatterRule>& Matter, const FMeridianDreamFieldState& Before,
		const FMeridianDreamFieldState& After, const FBox& PlayerBefore, const FBox& PlayerAfter, bool bOtherGroundUnderFeet,
		int32& OutMatterIndex)
	{
		const bool bPlayerMoves = !PlayerBefore.Min.Equals(PlayerAfter.Min, 1.0f) || !PlayerBefore.Max.Equals(PlayerAfter.Max, 1.0f);
		for (int32 Index = 0; Index < Matter.Num(); ++Index)
		{
			const FBox Was = SolidBox(Matter[Index], Before);
			const FBox Will = SolidBox(Matter[Index], After);
			OutMatterIndex = Index;
			if (Overlaps(Will, PlayerAfter))
			{
				if (bPlayerMoves)
				{
					return EUnsafe::LandingBlocked;
				}
				if (!Overlaps(Was, PlayerBefore))
				{
					return EUnsafe::FillsPlayerSpace;
				}
			}
			// A player carried away by a gravity turn leaves their ground behind, which is fine.
			if (!bPlayerMoves && !bOtherGroundUnderFeet && Overlaps(Was, FeetProbe(PlayerBefore)) && !Overlaps(Will, FeetProbe(PlayerAfter)))
			{
				return EUnsafe::RemovesGround;
			}
		}
		OutMatterIndex = INDEX_NONE;
		return EUnsafe::None;
	}
}
