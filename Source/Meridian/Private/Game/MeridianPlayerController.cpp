#include "Game/MeridianPlayerController.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Game/MeridianInputConfig.h"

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
