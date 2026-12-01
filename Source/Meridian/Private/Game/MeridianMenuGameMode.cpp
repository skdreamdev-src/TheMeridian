#include "Game/MeridianMenuGameMode.h"
#include "Audio/MeridianAudioSubsystem.h"
#include "Core/MeridianGameplayTags.h"
#include "Core/MeridianProfileAccess.h"
#include "Engine/GameInstance.h"
#include "GameFramework/SpectatorPawn.h"
#include "UI/MeridianMenuSubsystem.h"

AMeridianMenuGameMode::AMeridianMenuGameMode()
{
	DefaultPawnClass = ASpectatorPawn::StaticClass();
	bStartPlayersAsSpectators = true;
}

void AMeridianMenuGameMode::BeginPlay()
{
	Super::BeginPlay();
	UGameInstance* GameInstance = GetGameInstance();
	MeridianProfile::LogIfFailed(TEXT("MenuGameMode"), TEXT("MenuAudio"),
		GameInstance->GetSubsystem<UMeridianAudioSubsystem>()->EnterWorld(MeridianTags::World_W00_Meridian));
	GameInstance->GetSubsystem<UMeridianMenuSubsystem>()->ShowMainMenu();
}
