#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "MeridianInputConfig.generated.h"

class UInputAction;
class UInputMappingContext;
struct FMeridianControlSettings;

/**
 * Default Enhanced Input actions and key mapping, built in code so the game is playable without
 * authored input assets (keyboard/mouse and gamepad). Remapping UI can later swap in assets.
 */
UCLASS()
class MERIDIAN_API UMeridianInputConfig : public UObject
{
	GENERATED_BODY()

public:
	/** Process-wide instance (rooted). */
	static UMeridianInputConfig* Get();

	UPROPERTY() TObjectPtr<UInputAction> Move;
	UPROPERTY() TObjectPtr<UInputAction> Look;
	UPROPERTY() TObjectPtr<UInputAction> Jump;
	/** Sink while swimming or driving a submersible (Jump rises). */
	UPROPERTY() TObjectPtr<UInputAction> Descend;
	UPROPERTY() TObjectPtr<UInputAction> Interact;
	UPROPERTY() TObjectPtr<UInputAction> UseAbility;
	UPROPERTY() TObjectPtr<UInputAction> Save;
	UPROPERTY() TObjectPtr<UInputAction> Pause;
	/** Opens and closes the Field Book (decision 0021): Tab by default (remappable), View on a gamepad (fixed). */
	UPROPERTY() TObjectPtr<UInputAction> FieldBook;
	UPROPERTY() TArray<TObjectPtr<UInputAction>> DialogueChoices;
	UPROPERTY() TObjectPtr<UInputMappingContext> Context;

	/** Rebuilds the mapping context with the player's keys (MeridianControls), keeping the fixed ones (pause, look, dialogue). */
	void ApplyBindings(const FMeridianControlSettings& Controls);

	/** The key currently mapped to Action on the keyboard (or the gamepad), for prompts and tests. */
	TArray<FKey> KeysFor(const UInputAction* Action) const;
private:
	void Build();
};
