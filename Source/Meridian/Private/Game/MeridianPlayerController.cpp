#include "Game/MeridianPlayerController.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Game/MeridianInputConfig.h"
#include "Camera/PlayerCameraManager.h"
#include "Dream/MeridianGravityRoom.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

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
	const ACharacter* Character = Cast<ACharacter>(GetPawn());
	const UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;
	const FVector Gravity = Movement ? Movement->GetGravityDirection() : FVector::DownVector;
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
