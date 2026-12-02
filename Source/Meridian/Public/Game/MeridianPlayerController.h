#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "MeridianPlayerController.generated.h"

/**
 * Adds the default Enhanced Input mapping (UMeridianInputConfig) for the local player. With turned gravity (decision
 * 0018) the view is kept relative to the player's floor: looking works as usual on a ceiling and the camera rolls with
 * a gravity turn. With normal gravity it is the engine's own rotation update.
 */
UCLASS()
class MERIDIAN_API AMeridianPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	virtual void UpdateRotation(float DeltaTime) override;

	/** How many gravity turns the view cut to (comfort option, resets) and how many it rolled through (tests). */
	int32 GetViewCuts() const { return ViewCuts; }
	int32 GetViewRolls() const { return ViewRolls; }

	/** Prompts follow the device the player last pressed a button on (MeridianControls::PromptFor). */
	virtual bool InputKey(const FInputKeyEventArgs& Params) override;
	bool IsUsingGamepad() const { return bUsingGamepad; }
	void SetUsingGamepad(bool bGamepad) { bUsingGamepad = bGamepad; }

protected:
	virtual void BeginPlay() override;

private:
	/** The gravity the view used last frame, and the view's own (rolling) turn toward the character's gravity. */
	FVector LastGravity = FVector::DownVector;
	FVector ViewFrom = FVector::DownVector;
	FVector ViewTo = FVector::DownVector;
	FVector ViewRollAxis = FVector::ForwardVector;
	float ViewAlpha = 1.0f;
	int32 ViewCuts = 0;
	int32 ViewRolls = 0;
	bool bUsingGamepad = false;
};
