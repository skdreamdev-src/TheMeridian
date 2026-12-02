#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "MeridianHUD.generated.h"

/**
 * Graybox HUD drawn with the canvas (no widget assets): tracked objective, interaction prompt,
 * subtitles and dialogue choices (respecting accessibility settings), ability charges and feedback.
 * Final UI replaces it with UMG/Common UI; the data it reads stays the same.
 */
UCLASS()
class MERIDIAN_API AMeridianHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

	/** Readable name for a Character.* speaker ID ("Character.StationKeeper" -> "Station Keeper"). */
	static FString SpeakerDisplayName(FName SpeakerId);

private:
	/** Draws Text word-wrapped to MaxWidth from (X, Y); returns the Y below the last line. */
	float DrawWrapped(const FString& Text, float X, float Y, float MaxWidth, const FLinearColor& Color, float Scale);
	void DrawLine(const FString& Text, float X, float Y, const FLinearColor& Color, float Scale);

	/** Set each frame from the profile: dark plates behind HUD text. */
	bool bHighContrast = false;
};
