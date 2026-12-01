#include "Game/MeridianControls.h"
#include "Save/MeridianSaveTypes.h"

namespace MeridianControls
{
	namespace
	{
		struct FSlotDef
		{
			FName Id;
			FKey Default;
			bool bGamepad;
			FText Name;
		};

		const TArray<FSlotDef>& SlotDefs()
		{
			static const TArray<FSlotDef> Defs = {
				{ TEXT("MoveForward"), EKeys::W, false, NSLOCTEXT("Meridian", "SlotForward", "Move forward") },
				{ TEXT("MoveBack"), EKeys::S, false, NSLOCTEXT("Meridian", "SlotBack", "Move back") },
				{ TEXT("MoveLeft"), EKeys::A, false, NSLOCTEXT("Meridian", "SlotLeft", "Move left") },
				{ TEXT("MoveRight"), EKeys::D, false, NSLOCTEXT("Meridian", "SlotRight", "Move right") },
				{ TEXT("Jump"), EKeys::SpaceBar, false, NSLOCTEXT("Meridian", "SlotJump", "Jump") },
				{ TEXT("Descend"), EKeys::C, false, NSLOCTEXT("Meridian", "SlotDescend", "Sink (swimming, submersible)") },
				{ TEXT("Interact"), EKeys::E, false, NSLOCTEXT("Meridian", "SlotInteract", "Interact") },
				{ TEXT("Ability"), EKeys::Q, false, NSLOCTEXT("Meridian", "SlotAbility", "World ability") },
				{ TEXT("QuickSave"), EKeys::F5, false, NSLOCTEXT("Meridian", "SlotSave", "Quick save") },
				{ TEXT("PadJump"), EKeys::Gamepad_FaceButton_Bottom, true, NSLOCTEXT("Meridian", "SlotPadJump", "Jump (gamepad)") },
				{ TEXT("PadDescend"), EKeys::Gamepad_LeftShoulder, true, NSLOCTEXT("Meridian", "SlotPadDescend", "Sink (gamepad)") },
				{ TEXT("PadInteract"), EKeys::Gamepad_FaceButton_Left, true, NSLOCTEXT("Meridian", "SlotPadInteract", "Interact (gamepad)") },
				{ TEXT("PadAbility"), EKeys::Gamepad_FaceButton_Top, true, NSLOCTEXT("Meridian", "SlotPadAbility", "World ability (gamepad)") },
			};
			return Defs;
		}

		const FSlotDef* FindSlot(FName Slot)
		{
			return SlotDefs().FindByPredicate([Slot](const FSlotDef& Def) { return Def.Id == Slot; });
		}
	}

	const TArray<FName>& Slots()
	{
		static const TArray<FName> Ids = []()
		{
			TArray<FName> Result;
			for (const FSlotDef& Def : SlotDefs())
			{
				Result.Add(Def.Id);
			}
			return Result;
		}();
		return Ids;
	}

	bool IsGamepadSlot(FName Slot)
	{
		const FSlotDef* Def = FindSlot(Slot);
		return Def && Def->bGamepad;
	}

	FKey DefaultKey(FName Slot)
	{
		const FSlotDef* Def = FindSlot(Slot);
		return Def ? Def->Default : EKeys::Invalid;
	}

	FKey KeyFor(const FMeridianControlSettings& Settings, FName Slot)
	{
		const FKey* Chosen = Settings.KeyBindings.Find(Slot);
		return Chosen && Chosen->IsValid() ? *Chosen : DefaultKey(Slot);
	}

	FText SlotName(FName Slot)
	{
		const FSlotDef* Def = FindSlot(Slot);
		return Def ? Def->Name : FText::FromName(Slot);
	}

	bool IsReserved(const FKey& Key)
	{
		static const TSet<FKey> Fixed = { EKeys::Escape, EKeys::Gamepad_Special_Right, EKeys::Gamepad_Special_Left, EKeys::Gamepad_FaceButton_Right,
			EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Gamepad_DPad_Up, EKeys::Gamepad_DPad_Right, EKeys::Gamepad_DPad_Down,
			EKeys::Gamepad_DPad_Left, EKeys::LeftMouseButton };
		return !Key.IsValid() || Fixed.Contains(Key) || Key.IsAxis1D() || Key.IsAxis2D() || Key.IsAxis3D();
	}

	FMeridianResult Rebind(FMeridianControlSettings& Settings, FName Slot, const FKey& Key, FText& OutMessage)
	{
		const FSlotDef* Def = FindSlot(Slot);
		if (!Def)
		{
			OutMessage = NSLOCTEXT("Meridian", "RebindUnknown", "That action cannot be rebound.");
			return FMeridianResult::Fail(EMeridianReason::InvalidArgument, Slot.ToString());
		}
		if (IsReserved(Key))
		{
			OutMessage = FText::Format(NSLOCTEXT("Meridian", "RebindReserved", "{0} is reserved (menus and looking must always work)."), Key.GetDisplayName());
			return FMeridianResult::Fail(EMeridianReason::InvalidArgument, Key.ToString());
		}
		if (Key.IsGamepadKey() != Def->bGamepad)
		{
			OutMessage = Def->bGamepad ? NSLOCTEXT("Meridian", "RebindNeedsPad", "Press a gamepad button for this action.")
				: NSLOCTEXT("Meridian", "RebindNeedsKey", "Press a keyboard or mouse key for this action.");
			return FMeridianResult::Fail(EMeridianReason::InvalidArgument, Key.ToString());
		}
		const FKey Old = KeyFor(Settings, Slot);
		FName Displaced;
		for (const FSlotDef& Other : SlotDefs())
		{
			if (Other.Id != Slot && Other.bGamepad == Def->bGamepad && KeyFor(Settings, Other.Id) == Key)
			{
				Displaced = Other.Id;
				break;
			}
		}
		Settings.KeyBindings.Add(Slot, Key);
		if (!Displaced.IsNone())
		{
			Settings.KeyBindings.Add(Displaced, Old); // swap: nothing is left unbound
			OutMessage = FText::Format(NSLOCTEXT("Meridian", "RebindSwap", "{0}: {1}. {2} moved to {3}."), Def->Name, Key.GetDisplayName(),
				SlotName(Displaced), Old.GetDisplayName());
		}
		else
		{
			OutMessage = FText::Format(NSLOCTEXT("Meridian", "Rebound", "{0}: {1}."), Def->Name, Key.GetDisplayName());
		}
		return FMeridianResult::Ok();
	}

	void ResetToDefaults(FMeridianControlSettings& Settings)
	{
		Settings.KeyBindings.Reset();
	}

	FMeridianResult Validate(const FMeridianControlSettings& Settings)
	{
		for (const TPair<FName, FKey>& Binding : Settings.KeyBindings)
		{
			const FSlotDef* Def = FindSlot(Binding.Key);
			if (!Def || IsReserved(Binding.Value) || Binding.Value.IsGamepadKey() != Def->bGamepad)
			{
				return FMeridianResult::Fail(EMeridianReason::SaveValidationFailed, FString::Printf(TEXT("binding %s = %s"), *Binding.Key.ToString(), *Binding.Value.ToString()));
			}
		}
		TSet<FKey> Used;
		for (const FSlotDef& Def : SlotDefs())
		{
			const FKey Key = KeyFor(Settings, Def.Id);
			if (Used.Contains(Key))
			{
				return FMeridianResult::Fail(EMeridianReason::SaveValidationFailed, FString::Printf(TEXT("%s is bound twice"), *Key.ToString()));
			}
			Used.Add(Key);
		}
		return FMeridianResult::Ok();
	}
}

namespace MeridianHudPalette
{
	FLinearColor Signal(EMeridianHudSignal Signal, EMeridianColourVision Vision)
	{
		auto Srgb = [](uint8 R, uint8 G, uint8 B) { return FLinearColor(FColor(R, G, B)); };
		switch (Vision)
		{
		case EMeridianColourVision::RedGreen: // Okabe-Ito: blue / orange / vermillion, separated by hue and lightness
			switch (Signal)
			{
			case EMeridianHudSignal::Calm: return Srgb(86, 180, 233);
			case EMeridianHudSignal::Caution: return Srgb(240, 228, 66);
			case EMeridianHudSignal::Danger: return Srgb(213, 94, 0);
			case EMeridianHudSignal::Accent: return Srgb(204, 121, 167);
			}
			break;
		case EMeridianColourVision::BlueYellow: // tritan-safe: the red-cyan axis survives; calm is also much lighter than danger
			switch (Signal)
			{
			case EMeridianHudSignal::Calm: return Srgb(86, 180, 233);
			case EMeridianHudSignal::Caution: return Srgb(204, 121, 167);
			case EMeridianHudSignal::Danger: return Srgb(213, 94, 0);
			case EMeridianHudSignal::Accent: return Srgb(230, 230, 230);
			}
			break;
		case EMeridianColourVision::Standard:
			break;
		}
		switch (Signal)
		{
		case EMeridianHudSignal::Calm: return FLinearColor(0.5f, 0.9f, 0.6f);
		case EMeridianHudSignal::Caution: return FLinearColor(1.0f, 0.75f, 0.2f);
		case EMeridianHudSignal::Danger: return FLinearColor(1.0f, 0.25f, 0.2f);
		case EMeridianHudSignal::Accent: return FLinearColor(0.4f, 0.95f, 1.0f);
		}
		return FLinearColor::White;
	}
}
