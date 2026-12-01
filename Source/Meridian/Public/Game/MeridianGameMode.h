#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Quest/MeridianQuestTypes.h"
#include "MeridianGameMode.generated.h"

class UMeridianWorldDefinition;

/**
 * Game mode for the hub and every world map:
 *  - makes sure a profile is active (loads the front end's selected slot, the most recent save; -MeridianNewGame starts fresh);
 *  - spawns the player at the arrival point the pending travel or the profile asks for;
 *  - completes a pending portal travel once the player exists (NotifyArrivalComplete) and autosaves;
 *  - turns quest events into player feedback.
 */
UCLASS()
class MERIDIAN_API AMeridianGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AMeridianGameMode();

	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
	virtual void HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer) override;

	/** World definition whose map is the currently loaded level (null for maps that are not a world). */
	const UMeridianWorldDefinition* FindLoadedWorldDefinition() const;

protected:
	virtual void BeginPlay() override;

private:
	void EnsureActiveProfile();
	void SyncProfileToLoadedMap();

	UFUNCTION()
	void HandleQuestStateChanged(FName QuestId, EMeridianQuestState NewState);
};
