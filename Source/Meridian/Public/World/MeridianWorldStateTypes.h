#pragma once

#include "CoreMinimal.h"
#include "Core/MeridianResult.h"
#include "MeridianWorldStateTypes.generated.h"

/** Value type of a documented world-state key. ("Set" from the matrix is added when a milestone needs it.) */
UENUM(BlueprintType)
enum class EMeridianStateType : uint8
{
	Bool,
	Int,
	Enum
};

/**
 * Documentation + type contract for one world-state key
 * (ProjectBrief/DESIGN/Narrative/World_State_Matrix.md). Every key needs a description,
 * save handling, migration behaviour and at least one test.
 */
USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianStateKeyDef
{
	GENERATED_BODY()

	/** Key name exactly as in the World State Matrix, e.g. Anchor_Echoes_Restored. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WorldState")
	FName Key;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WorldState")
	EMeridianStateType Type = EMeridianStateType::Bool;

	/** What sets it and its visible consequence. Required. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WorldState")
	FString Description;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WorldState")
	bool DefaultBool = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WorldState")
	int32 DefaultInt = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WorldState")
	int32 MinInt = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WorldState")
	int32 MaxInt = 0;

	/** Allowed enum values; the first entry is the default. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WorldState")
	TArray<FName> EnumValues;
};

/** Persisted value of one key. */
USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianStateValue
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "WorldState")
	EMeridianStateType Type = EMeridianStateType::Bool;

	UPROPERTY(BlueprintReadOnly, Category = "WorldState")
	bool BoolValue = false;

	UPROPERTY(BlueprintReadOnly, Category = "WorldState")
	int32 IntValue = 0;

	UPROPERTY(BlueprintReadOnly, Category = "WorldState")
	FName EnumValue;
};

/**
 * An authored change to one world-state key (e.g. a quest's completion effect or a dialogue consequence).
 * Only the value field matching Type is used.
 */
USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianStateEffect
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WorldState")
	FName Key;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WorldState")
	EMeridianStateType Type = EMeridianStateType::Bool;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WorldState", meta = (EditCondition = "Type == EMeridianStateType::Bool", EditConditionHides))
	bool BoolValue = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WorldState", meta = (EditCondition = "Type == EMeridianStateType::Int", EditConditionHides))
	int32 IntValue = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WorldState", meta = (EditCondition = "Type == EMeridianStateType::Enum", EditConditionHides))
	FName EnumValue;
};

/** Registry of documented keys. Unregistered keys are rejected: no hidden, undocumented flags. */
class MERIDIAN_API FMeridianWorldStateRegistry
{
public:
	FMeridianResult Register(const FMeridianStateKeyDef& Def);
	const FMeridianStateKeyDef* Find(FName Key) const;
	int32 Num() const { return Keys.Num(); }

	/** The project's registry: only the keys required by the active milestone. */
	static const FMeridianWorldStateRegistry& Project();

private:
	TMap<FName, FMeridianStateKeyDef> Keys;
};

/** The persisted world-state store (lives inside the save). All access is checked against a registry. */
USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianWorldStateStore
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "WorldState")
	TMap<FName, FMeridianStateValue> Values;

	FMeridianResult SetBool(const FMeridianWorldStateRegistry& Registry, FName Key, bool Value);
	FMeridianResult SetInt(const FMeridianWorldStateRegistry& Registry, FName Key, int32 Value);
	FMeridianResult SetEnum(const FMeridianWorldStateRegistry& Registry, FName Key, FName Value);

	/** Applies an authored effect with the same checks as the typed setters (registered key, matching type, range). */
	FMeridianResult Apply(const FMeridianWorldStateRegistry& Registry, const FMeridianStateEffect& Effect);

	/** Getters return the key's documented default when it has never been set. */
	FMeridianResult GetBool(const FMeridianWorldStateRegistry& Registry, FName Key, bool& OutValue) const;
	FMeridianResult GetInt(const FMeridianWorldStateRegistry& Registry, FName Key, int32& OutValue) const;
	FMeridianResult GetEnum(const FMeridianWorldStateRegistry& Registry, FName Key, FName& OutValue) const;

	/** Every stored value must belong to a registered key, match its type and be in range. */
	FMeridianResult ValidateAgainst(const FMeridianWorldStateRegistry& Registry) const;
};
