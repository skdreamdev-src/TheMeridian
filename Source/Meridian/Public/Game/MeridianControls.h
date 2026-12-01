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
	/** Keyboard slots: MoveForward, MoveBack, MoveLeft, MoveRight, Jump, Descend, Interact, Ability, QuickSave. Gamepad slots: PadJump, PadDescend, PadInteract, PadAbility. */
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
