#include "Ecology/MeridianEcologyTypes.h"
#include "Core/MeridianGameplayTags.h"

namespace MeridianEcology
{
	namespace
	{
		const TCHAR* KindName(EMeridianSignKind Kind)
		{
			switch (Kind)
			{
			case EMeridianSignKind::Track: return TEXT("Track");
			case EMeridianSignKind::Call: return TEXT("Call");
			case EMeridianSignKind::Feeding: return TEXT("Feeding");
			case EMeridianSignKind::CameraTrap: return TEXT("CameraTrap");
			case EMeridianSignKind::Sighting: return TEXT("Sighting");
			}
			return TEXT("Unknown");
		}

		FText KindText(EMeridianSignKind Kind)
		{
			switch (Kind)
			{
			case EMeridianSignKind::Track: return NSLOCTEXT("Meridian", "SignTrack", "track");
			case EMeridianSignKind::Call: return NSLOCTEXT("Meridian", "SignCall", "call");
			case EMeridianSignKind::Feeding: return NSLOCTEXT("Meridian", "SignFeeding", "feeding sign");
			case EMeridianSignKind::CameraTrap: return NSLOCTEXT("Meridian", "SignCamera", "camera trap");
			case EMeridianSignKind::Sighting: return NSLOCTEXT("Meridian", "SignSighting", "sighting");
			}
			return FText::GetEmpty();
		}

		constexpr EMeridianSignKind AllKinds[] = { EMeridianSignKind::Sighting, EMeridianSignKind::CameraTrap, EMeridianSignKind::Track,
			EMeridianSignKind::Call, EMeridianSignKind::Feeding };
	}

	FName SignEvidenceId(FName SpeciesId, EMeridianSignKind Kind, const FString& Segment)
	{
		return FName(*FString::Printf(TEXT("Evidence.%s.Sign.%s.%s"), *Segment, *SpeciesId.ToString(), KindName(Kind)));
	}

	FString WorldSegment(FGameplayTag WorldId)
	{
		TArray<FString> Parts;
		WorldId.ToString().ParseIntoArray(Parts, TEXT("."));
		return Parts.Num() >= 2 && Parts[0] == TEXT("World") ? Parts[1] : FString(TEXT("W04"));
	}

	bool IsObservationAbility(FGameplayTag AbilityId)
	{
		return AbilityId == MeridianTags::Ability_FieldEcology || AbilityId == MeridianTags::Ability_FieldStudy;
	}

	float SignWeight(EMeridianSignKind Kind)
	{
		switch (Kind)
		{
		case EMeridianSignKind::Sighting: return 0.6f;
		case EMeridianSignKind::CameraTrap: return 0.5f;
		case EMeridianSignKind::Track: return 0.3f;
		case EMeridianSignKind::Call: return 0.3f;
		case EMeridianSignKind::Feeding: return 0.2f;
		}
		return 0.0f;
	}

	float Confidence(const TSet<EMeridianSignKind>& Signs)
	{
		float Doubt = 1.0f;
		for (const EMeridianSignKind Kind : Signs)
		{
			Doubt *= 1.0f - SignWeight(Kind);
		}
		return 1.0f - Doubt;
	}

	float ConfidenceFromJournal(const TArray<FName>& EvidenceIds, FName SpeciesId, TSet<EMeridianSignKind>* OutSigns)
	{
		TSet<EMeridianSignKind> Signs;
		for (const EMeridianSignKind Kind : AllKinds)
		{
			for (const FGameplayTag& World : MeridianTags::GetAllWorldIds())
			{
				if (EvidenceIds.Contains(SignEvidenceId(SpeciesId, Kind, WorldSegment(World))))
				{
					Signs.Add(Kind);
					break;
				}
			}
		}
		if (OutSigns)
		{
			*OutSigns = Signs;
		}
		return Confidence(Signs);
	}

	EMeridianConfidence Level(float Value)
	{
		if (Value <= 0.0f)
		{
			return EMeridianConfidence::None;
		}
		if (Value < 0.4f)
		{
			return EMeridianConfidence::Possible;
		}
		return Value < 0.75f ? EMeridianConfidence::Probable : EMeridianConfidence::Confirmed;
	}

	FText Describe(const FText& SpeciesName, const TSet<EMeridianSignKind>& Signs)
	{
		static const FText Levels[] = { NSLOCTEXT("Meridian", "ConfNone", "no record"), NSLOCTEXT("Meridian", "ConfPossible", "possible"),
			NSLOCTEXT("Meridian", "ConfProbable", "probable"), NSLOCTEXT("Meridian", "ConfConfirmed", "confirmed") };
		TArray<FText> Parts;
		for (const EMeridianSignKind Kind : AllKinds)
		{
			if (Signs.Contains(Kind))
			{
				Parts.Add(KindText(Kind));
			}
		}
		const EMeridianConfidence Conf = Level(Confidence(Signs));
		return FText::Format(NSLOCTEXT("Meridian", "SpeciesConfidence", "{0}: {1} ({2})"), SpeciesName, Levels[static_cast<int32>(Conf)],
			FText::Join(NSLOCTEXT("Meridian", "SignSeparator", ", "), Parts));
	}

	EMeridianWildlifeState UpdateAwareness(FMeridianWildlifeAwareness& A, float Distance, float DeltaSeconds, const FMeridianWildlifeParams& P)
	{
		const float Dt = FMath::Max(DeltaSeconds, 0.0f);
		const bool bAware = Distance <= P.AwarenessRadius;
		const bool bCrowded = Distance <= P.ComfortRadius;
		A.AloneSeconds = bAware ? 0.0f : A.AloneSeconds + Dt;

		switch (A.State)
		{
		case EMeridianWildlifeState::Calm:
			if (bAware)
			{
				A.State = EMeridianWildlifeState::Wary;
				A.CrowdedSeconds = 0.0f;
			}
			break;
		case EMeridianWildlifeState::Wary:
			A.CrowdedSeconds = bCrowded ? A.CrowdedSeconds + Dt : 0.0f; // stepping back resets the warning
			if (A.CrowdedSeconds >= P.ReactSeconds)
			{
				A.State = EMeridianWildlifeState::Reacting;
				++A.Disturbances;
			}
			else if (A.AloneSeconds >= P.SettleSeconds)
			{
				A.State = EMeridianWildlifeState::Calm;
			}
			break;
		case EMeridianWildlifeState::Reacting:
			// A reaction runs its course (the animal has fled or charged); it calms once left alone.
			if (A.AloneSeconds >= P.SettleSeconds)
			{
				A.State = EMeridianWildlifeState::Calm;
				A.CrowdedSeconds = 0.0f;
			}
			break;
		}
		return A.State;
	}
}
