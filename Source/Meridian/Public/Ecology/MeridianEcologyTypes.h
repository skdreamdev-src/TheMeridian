#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "MeridianEcologyTypes.generated.h"

/**
 * Field Ecology (ProjectBrief/DESIGN/Worlds/04_Wild_Earth.md) and Field Study (08_Primeval.md): observation records
 * confidence, not omniscient facts. Each sign the player records is journal evidence
 * "Evidence.<World>.Sign.<Species>.<Kind>" (W04 in Wild Earth, W08 in Primeval), so observations persist with the
 * save without any schema change; confidence is derived from the recorded signs, wherever they were recorded.
 */
UENUM(BlueprintType)
enum class EMeridianSignKind : uint8
{
	Track,
	Call,
	Feeding,
	CameraTrap,
	Sighting
};

UENUM(BlueprintType)
enum class EMeridianConfidence : uint8
{
	None,
	Possible,
	Probable,
	Confirmed
};

/** Two wildlife behaviour sets (the vertical slice asks for two). */
UENUM(BlueprintType)
enum class EMeridianTemperament : uint8
{
	/** Prey: freezes, then flees from a close approach; returns to calm once left alone. */
	Skittish,
	/** Holds its ground: warns with a display, then bluff-charges if crowded. Never harms. */
	Territorial
};

UENUM(BlueprintType)
enum class EMeridianWildlifeState : uint8
{
	Calm,
	/** Skittish: frozen, watching. Territorial: display (head lowered, warning). */
	Wary,
	/** Skittish: running to its retreat. Territorial: bluff charge. */
	Reacting
};

USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianWildlifeParams
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wildlife")
	EMeridianTemperament Temperament = EMeridianTemperament::Skittish;

	/** Inside this the animal notices the player (Calm -> Wary). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wildlife", meta = (ClampMin = "100"))
	float AwarenessRadius = 1500.0f;

	/** Inside this, staying Wary for ReactSeconds makes it react (flee / bluff-charge). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wildlife", meta = (ClampMin = "50"))
	float ComfortRadius = 800.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wildlife", meta = (ClampMin = "0"))
	float ReactSeconds = 1.5f;

	/** Seconds with the player outside AwarenessRadius before it settles back to Calm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wildlife", meta = (ClampMin = "0"))
	float SettleSeconds = 4.0f;
};

USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianWildlifeAwareness
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Wildlife")
	EMeridianWildlifeState State = EMeridianWildlifeState::Calm;

	/** Seconds spent crowded (inside ComfortRadius) while Wary. */
	float CrowdedSeconds = 0.0f;

	/** Seconds the player has been out of awareness range. */
	float AloneSeconds = 0.0f;

	/** Times this animal was pushed into reacting: the local "disturbance level". */
	UPROPERTY(BlueprintReadOnly, Category = "Wildlife")
	int32 Disturbances = 0;
};

namespace MeridianEcology
{
	/** Evidence ID for a recorded sign: Evidence.<WorldSegment>.Sign.<Species>.<Kind> (Wild Earth's W04 by default). */
	MERIDIAN_API FName SignEvidenceId(FName SpeciesId, EMeridianSignKind Kind, const FString& WorldSegment = TEXT("W04"));

	/** "W08" for World.W08.Primeval; "W04" when the tag is not a world. */
	MERIDIAN_API FString WorldSegment(FGameplayTag WorldId);

	/** Field Ecology (Wild Earth) and Field Study (Primeval) are the same observation verb in two worlds. */
	MERIDIAN_API bool IsObservationAbility(FGameplayTag AbilityId);

	/** How much one sign of a kind is worth (0-1): sighting > camera trap > track/call > feeding. */
	MERIDIAN_API float SignWeight(EMeridianSignKind Kind);

	/** Combined confidence from the kinds of sign recorded (each kind counts once): 1 - product of (1 - weight). */
	MERIDIAN_API float Confidence(const TSet<EMeridianSignKind>& Signs);

	/** Confidence from a journal: which sign kinds of SpeciesId it holds. */
	MERIDIAN_API float ConfidenceFromJournal(const TArray<FName>& EvidenceIds, FName SpeciesId, TSet<EMeridianSignKind>* OutSigns = nullptr);

	/** Possible < 0.4 <= Probable < 0.75 <= Confirmed. */
	MERIDIAN_API EMeridianConfidence Level(float Confidence);

	/** Player-facing wording that keeps uncertainty visible ("Lynx: probable (track, call)"). */
	MERIDIAN_API FText Describe(const FText& SpeciesName, const TSet<EMeridianSignKind>& Signs);

	/** Advances an animal's awareness of the player. Returns the state after the update. */
	MERIDIAN_API EMeridianWildlifeState UpdateAwareness(FMeridianWildlifeAwareness& Awareness, float DistanceToPlayer, float DeltaSeconds,
		const FMeridianWildlifeParams& Params);
}
