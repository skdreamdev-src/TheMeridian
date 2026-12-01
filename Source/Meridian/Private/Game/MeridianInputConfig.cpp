#include "Game/MeridianInputConfig.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "InputCoreTypes.h"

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
	Interact = MakeInputAction(this, TEXT("IA_Interact"), EInputActionValueType::Boolean);
	UseAbility = MakeInputAction(this, TEXT("IA_UseAbility"), EInputActionValueType::Boolean);
	Save = MakeInputAction(this, TEXT("IA_QuickSave"), EInputActionValueType::Boolean);
	Pause = MakeInputAction(this, TEXT("IA_Pause"), EInputActionValueType::Boolean);
	Pause->bTriggerWhenPaused = true;
	for (int32 Index = 1; Index <= 4; ++Index)
	{
		DialogueChoices.Add(MakeInputAction(this, *FString::Printf(TEXT("IA_DialogueChoice%d"), Index), EInputActionValueType::Boolean));
	}

	Context = NewObject<UInputMappingContext>(this, TEXT("IMC_Default"));

	// Move: W/S on Y (swizzle), A/D on X; gamepad left stick.
	MapDirection(Context, Move, EKeys::W, /*Swizzle*/ true, /*Negate*/ false);
	MapDirection(Context, Move, EKeys::S, true, true);
	MapDirection(Context, Move, EKeys::D, false, false);
	MapDirection(Context, Move, EKeys::A, false, true);
	Context->MapKey(Move, EKeys::Gamepad_Left2D);

	// Look: mouse (Y inverted to camera pitch convention) and right stick.
	FEnhancedActionKeyMapping& Mouse = Context->MapKey(Look, EKeys::Mouse2D);
	UInputModifierNegate* InvertY = NewObject<UInputModifierNegate>(Context);
	InvertY->bX = false;
	InvertY->bY = true;
	Mouse.Modifiers.Add(InvertY);
	Context->MapKey(Look, EKeys::Gamepad_Right2D);

	Context->MapKey(Jump, EKeys::SpaceBar);
	Context->MapKey(Jump, EKeys::Gamepad_FaceButton_Bottom);
	Context->MapKey(Interact, EKeys::E);
	Context->MapKey(Interact, EKeys::Gamepad_FaceButton_Left);
	Context->MapKey(UseAbility, EKeys::Q);
	Context->MapKey(Pause, EKeys::Escape);
	Context->MapKey(Pause, EKeys::Gamepad_Special_Right);
	Context->MapKey(UseAbility, EKeys::Gamepad_FaceButton_Top);
	Context->MapKey(Save, EKeys::F5);

	const FKey ChoiceKeys[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four };
	const FKey ChoicePads[] = { EKeys::Gamepad_DPad_Up, EKeys::Gamepad_DPad_Right, EKeys::Gamepad_DPad_Down, EKeys::Gamepad_DPad_Left };
	for (int32 Index = 0; Index < DialogueChoices.Num(); ++Index)
	{
		Context->MapKey(DialogueChoices[Index], ChoiceKeys[Index]);
		Context->MapKey(DialogueChoices[Index], ChoicePads[Index]);
	}
}
