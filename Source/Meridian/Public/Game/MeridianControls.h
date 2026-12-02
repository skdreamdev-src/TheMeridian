#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "Core/MeridianResult.h"

struct FMeridianControlSettings;
enum class EMeridianColourVision : uint8;

/**
 * Remappable controls (ProjectBrief/DESIGN/04_UI_UX.md accessibility list: "remapping"). Each slot is one key
 * for one action on one device. A rebinding that takes a key used by another slot swaps the two, so no action
 * is ever left unbound. Escape, Start and the mouse and stick axes are reserved: menus and looking must always work.
 */
namespace MeridianControls
{
	/** Keyboard slots: MoveForward, MoveBack, MoveLeft, MoveRight, Jump, Descend, Interact, Ability, QuickSave, FieldBook. Gamepad slots: PadJump, PadDescend, PadInteract, PadAbility. */
	MERIDIAN_API const TArray<FName>& Slots();
	MERIDIAN_API bool IsGamepadSlot(FName Slot);
	MERIDIAN_API FKey DefaultKey(FName Slot);

	/** The key the player chose for Slot, or its default. */
	MERIDIAN_API FKey KeyFor(const FMeridianControlSettings& Settings, FName Slot);

	/** "Interact" for the menu. */
	MERIDIAN_API FText SlotName(FName Slot);

	MERIDIAN_API bool IsReserved(const FKey& Key);

	/**
	 * Binds Key to Slot. Refuses unknown slots, reserved keys and keys from the wrong device. If another slot on the
	 * same device has Key, that slot takes Slot's old key. OutMessage says what changed ("Interact: F. Jump moved to E.").
	 */
	MERIDIAN_API FMeridianResult Rebind(FMeridianControlSettings& Settings, FName Slot, const FKey& Key, FText& OutMessage);

	MERIDIAN_API void ResetToDefaults(FMeridianControlSettings& Settings);

	/** Every stored binding is a known slot with a valid, unreserved key of the right device, and no key is used twice. */
	MERIDIAN_API FMeridianResult Validate(const FMeridianControlSettings& Settings);

	/**
	 * Prompts use the player's actual bindings (04_UI_UX.md: "Prompts use actual input bindings rather than hardcoded
	 * E or A"). PromptName is the short name a prompt shows: "Q", "Space", "Tab"; gamepad buttons by the Xbox layout's
	 * labels ("Y", "LB", "View") until platform glyphs exist.
	 */
	MERIDIAN_API FText PromptName(const FKey& Key);

	/** The key Action (Interact, Ability, Jump, Descend, QuickSave, FieldBook) is on for the device in use; keyboard when the pad has none. */
	MERIDIAN_API FKey PromptKey(const FMeridianControlSettings& Settings, FName Action, bool bGamepad);

	/** The actions a prompt token can name. */
	MERIDIAN_API const TArray<FName>& PromptActions();

	/** Replaces the tokens [Interact], [Ability], [Jump], [Descend], [QuickSave] and [FieldBook] with the bound keys ("[Q]", or "[Y]" on a pad). */
	MERIDIAN_API FText ResolvePrompts(const FText& Text, const FMeridianControlSettings& Settings, bool bGamepad);

	/** Whether the local player last pressed a gamepad button (AMeridianPlayerController keeps track). */
	MERIDIAN_API bool IsGamepadInUse(const UObject* WorldContext);

	/** PromptName for Action with the active profile's bindings and the device in use. */
	MERIDIAN_API FText PromptFor(const UObject* WorldContext, FName Action);
}

/** HUD signal colours that stay distinguishable for common colour-vision differences (text labels always accompany them). */
enum class EMeridianHudSignal : uint8
{
	Calm,
	Caution,
	Danger,
	Accent
};

namespace MeridianHudPalette
{
	MERIDIAN_API FLinearColor Signal(EMeridianHudSignal Signal, EMeridianColourVision Vision);
}
