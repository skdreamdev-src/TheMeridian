#include "Interaction/MeridianInteractionTypes.h"

namespace
{
	/** Strict "A is a better target than B" ordering. */
	bool IsBetterCandidate(const FMeridianInteractionCandidate& A, const FMeridianInteractionCandidate& B)
	{
		if (A.Priority != B.Priority)
		{
			return A.Priority > B.Priority;
		}
		if (!FMath::IsNearlyEqual(A.ViewDot, B.ViewDot, KINDA_SMALL_NUMBER))
		{
			return A.ViewDot > B.ViewDot;
		}
		return A.Distance < B.Distance;
	}
}

namespace MeridianInteraction
{
	bool IsEligible(const FMeridianInteractionCandidate& Candidate, const FMeridianInteractionRules& Rules)
	{
		return Candidate.bCanInteract
			&& Candidate.bHasLineOfSight
			&& Candidate.Distance <= Rules.MaxDistance
			&& Candidate.ViewDot >= Rules.MinViewDot;
	}

	int32 SelectTarget(const TArray<FMeridianInteractionCandidate>& Candidates, const FMeridianInteractionRules& Rules, int32 CurrentIndex)
	{
		int32 Best = INDEX_NONE;
		for (int32 Index = 0; Index < Candidates.Num(); ++Index)
		{
			if (IsEligible(Candidates[Index], Rules) && (Best == INDEX_NONE || IsBetterCandidate(Candidates[Index], Candidates[Best])))
			{
				Best = Index;
			}
		}

		const bool bCurrentStillEligible = Candidates.IsValidIndex(CurrentIndex) && IsEligible(Candidates[CurrentIndex], Rules);
		if (bCurrentStillEligible && Best != CurrentIndex)
		{
			const FMeridianInteractionCandidate& Current = Candidates[CurrentIndex];
			const FMeridianInteractionCandidate& Challenger = Candidates[Best];
			const bool bClearlyBetter = Challenger.Priority > Current.Priority
				|| (Challenger.Priority == Current.Priority && Challenger.ViewDot - Current.ViewDot > Rules.SwitchDotMargin);
			if (!bClearlyBetter)
			{
				return CurrentIndex;
			}
		}
		return Best;
	}
}
