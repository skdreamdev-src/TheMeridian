#include "Game/MeridianPlayerController.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Game/MeridianInputConfig.h"
#include "Camera/PlayerCameraManager.h"
#include "Dream/MeridianGravityRoom.h"
#include "Core/MeridianProfileAccess.h"
#include "Game/MeridianCharacter.h"
#include "Save/MeridianSaveTypes.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputKeyEventArgs.h"

void AMeridianPlayerController::BeginPlay()
{
	Super::BeginPlay();
	if (UEnhancedInputLocalPlayerSubsystem* Input = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		Input->AddMappingContext(UMeridianInputConfig::Get()->Context, /*Priority*/ 0);
	}
	SetInputMode(FInputModeGameOnly());
	bShowMouseCursor = false;
}

void AMeridianPlayerController::UpdateRotation(float DeltaTime)
{
	AMeridianCharacter* Walker = Cast<AMeridianCharacter>(GetPawn());
	const UCharacterMovementComponent* Movement = Walker ? Walker->GetCharacterMovement() : nullptr;
	const FVector Physical = Movement ? Movement->GetGravityDirection() : FVector::DownVector;
	if (!Physical.Equals(ViewTo, 0.001f))
	{
		// The character's gravity turned (at once): the view rolls to the new floor about its own forward axis, or cuts
		// (the comfort option, and always after a reset or recovery).
		const FMeridianSaveData* Profile = MeridianProfile::GetActive(this);
		const bool bCut = (Walker && Walker->ConsumeViewCut()) || (Profile && Profile->Settings.Accessibility.bInstantGravityTurns);
		ViewFrom = LastGravity;
		ViewTo = Physical;
		ViewRollAxis = GetControlRotation().Vector();
		ViewAlpha = bCut ? 1.0f : 0.0f;
		++(bCut ? ViewCuts : ViewRolls);
	}
	if (ViewAlpha < 1.0f)
	{
		ViewAlpha = FMath::Min(1.0f, ViewAlpha + DeltaTime / MeridianGravity::TurnSeconds);
	}
	const FVector Gravity = ViewAlpha >= 1.0f ? ViewTo : MeridianGravity::Blend(ViewFrom, ViewTo, ViewAlpha, ViewRollAxis);
	if (Gravity.Equals(FVector::DownVector, 0.001f) && LastGravity.Equals(FVector::DownVector, 0.001f))
	{
		Super::UpdateRotation(DeltaTime);
		return;
	}

	// Carry the view through this frame's change of gravity (the camera rolls with the floor).
	FRotator ViewRotation = GetControlRotation();
	if (!LastGravity.Equals(Gravity, 0.0001f))
	{
		ViewRotation = (FQuat::FindBetweenNormals(LastGravity, Gravity) * ViewRotation.Quaternion()).Rotator();
	}
	LastGravity = Gravity.Equals(FVector::DownVector, 0.001f) ? FVector::DownVector : Gravity;

	// Look input and pitch limits apply on the current floor, then back to world space.
	ViewRotation = MeridianGravity::ToGravityRelative(ViewRotation, Gravity);
	FRotator DeltaRot(RotationInput);
	if (PlayerCameraManager)
	{
		PlayerCameraManager->ProcessViewRotation(DeltaTime, ViewRotation, DeltaRot);
	}
	else
	{
		ViewRotation += DeltaRot;
	}
	ViewRotation.Roll = 0.0f;
	SetControlRotation(MeridianGravity::ToWorld(ViewRotation, Gravity));
	if (APawn* const ViewPawn = GetPawnOrSpectator())
	{
		ViewPawn->FaceRotation(ViewRotation, DeltaTime);
	}
}

bool AMeridianPlayerController::InputKey(const FInputKeyEventArgs& Params)
{
	if (Params.Event == IE_Pressed)
	{
		bUsingGamepad = Params.Key.IsGamepadKey();
	}
	return Super::InputKey(Params);
}
