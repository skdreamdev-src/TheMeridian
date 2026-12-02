#include "Game/MeridianInputConfig.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "InputCoreTypes.h"
#include "Game/MeridianControls.h"
#include "Save/MeridianSaveTypes.h"

namespace
{
	UInputAction* MakeInputAction(UObject* Outer, const TCHAR* Name, EInputActionValueType ValueType)
	{
		UInputAction* Action = NewObject<UInputAction>(Outer, Name);
		Action->ValueType = ValueType;
		return Action;
	}

	/** WASD-style digital key that drives one direction of a 2D axis. */
	void MapDirection(UInputMappingContext* Context, const UInputAction* Action, FKey Key, bool bSwizzle, bool bNegate)
	{
		FEnhancedActionKeyMapping& Mapping = Context->MapKey(Action, Key);
		if (bSwizzle)
		{
			Mapping.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(Context));
		}
		if (bNegate)
		{
			Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(Context));
		}
	}
}

UMeridianInputConfig* UMeridianInputConfig::Get()
{
	static UMeridianInputConfig* Instance = nullptr;
	if (!Instance)
	{
		Instance = NewObject<UMeridianInputConfig>(GetTransientPackage(), TEXT("MeridianDefaultInput"));
		Instance->AddToRoot();
		Instance->Build();
	}
	return Instance;
}

void UMeridianInputConfig::Build()
{
	Move = MakeInputAction(this, TEXT("IA_Move"), EInputActionValueType::Axis2D);
	Look = MakeInputAction(this, TEXT("IA_Look"), EInputActionValueType::Axis2D);
	Jump = MakeInputAction(this, TEXT("IA_Jump"), EInputActionValueType::Boolean);
	Descend = MakeInputAction(this, TEXT("IA_Descend"), EInputActionValueType::Boolean);
	Interact = MakeInputAction(this, TEXT("IA_Interact"), EInputActionValueType::Boolean);
	UseAbility = MakeInputAction(this, TEXT("IA_UseAbility"), EInputActionValueType::Boolean);
	Save = MakeInputAction(this, TEXT("IA_QuickSave"), EInputActionValueType::Boolean);
	Pause = MakeInputAction(this, TEXT("IA_Pause"), EInputActionValueType::Boolean);
	Pause->bTriggerWhenPaused = true;
	FieldBook = MakeInputAction(this, TEXT("IA_FieldBook"), EInputActionValueType::Boolean);
	for (int32 Index = 1; Index <= 4; ++Index)
	{
		DialogueChoices.Add(MakeInputAction(this, *FString::Printf(TEXT("IA_DialogueChoice%d"), Index), EInputActionValueType::Boolean));
	}

	Context = NewObject<UInputMappingContext>(this, TEXT("IMC_Default"));
	ApplyBindings(FMeridianControlSettings());
}

TArray<FKey> UMeridianInputConfig::KeysFor(const UInputAction* Action) const
{
	TArray<FKey> Keys;
	for (const FEnhancedActionKeyMapping& Mapping : Context->GetMappings())
	{
		if (Mapping.Action == Action)
		{
			Keys.Add(Mapping.Key);
		}
	}
	return Keys;
}

void UMeridianInputConfig::ApplyBindings(const FMeridianControlSettings& Controls)
{
	using namespace MeridianControls;
	Context->UnmapAll();

	// Move: forward/back on Y (swizzle), left/right on X; gamepad left stick.
	MapDirection(Context, Move, KeyFor(Controls, TEXT("MoveForward")), /*Swizzle*/ true, /*Negate*/ false);
	MapDirection(Context, Move, KeyFor(Controls, TEXT("MoveBack")), true, true);
	MapDirection(Context, Move, KeyFor(Controls, TEXT("MoveRight")), false, false);
	MapDirection(Context, Move, KeyFor(Controls, TEXT("MoveLeft")), false, true);
	Context->MapKey(Move, EKeys::Gamepad_Left2D);

	// Look: mouse (Y inverted to camera pitch convention) and right stick.
	FEnhancedActionKeyMapping& Mouse = Context->MapKey(Look, EKeys::Mouse2D);
	UInputModifierNegate* InvertY = NewObject<UInputModifierNegate>(Context);
	InvertY->bX = false;
	InvertY->bY = true;
	Mouse.Modifiers.Add(InvertY);
	Context->MapKey(Look, EKeys::Gamepad_Right2D);

	Context->MapKey(Jump, KeyFor(Controls, TEXT("Jump")));
	Context->MapKey(Jump, KeyFor(Controls, TEXT("PadJump")));
	Context->MapKey(Descend, KeyFor(Controls, TEXT("Descend")));
	Context->MapKey(Descend, KeyFor(Controls, TEXT("PadDescend")));
	Context->MapKey(Interact, KeyFor(Controls, TEXT("Interact")));
	Context->MapKey(Interact, KeyFor(Controls, TEXT("PadInteract")));
	Context->MapKey(UseAbility, KeyFor(Controls, TEXT("Ability")));
	Context->MapKey(UseAbility, KeyFor(Controls, TEXT("PadAbility")));
	Context->MapKey(Save, KeyFor(Controls, TEXT("QuickSave")));
	Context->MapKey(FieldBook, KeyFor(Controls, TEXT("FieldBook")));
	Context->MapKey(FieldBook, EKeys::Gamepad_Special_Left); // reserved: the book must always open on a pad
	Context->MapKey(Pause, EKeys::Escape); // reserved: menus must always open
	Context->MapKey(Pause, EKeys::Gamepad_Special_Right);

	const FKey ChoiceKeys[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four };
	const FKey ChoicePads[] = { EKeys::Gamepad_DPad_Up, EKeys::Gamepad_DPad_Right, EKeys::Gamepad_DPad_Down, EKeys::Gamepad_DPad_Left };
	for (int32 Index = 0; Index < DialogueChoices.Num(); ++Index)
	{
		Context->MapKey(DialogueChoices[Index], ChoiceKeys[Index]);
		Context->MapKey(DialogueChoices[Index], ChoicePads[Index]);
	}
}
