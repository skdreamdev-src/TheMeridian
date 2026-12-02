#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MeridianFeedbackSubsystem.generated.h"

/** What a message means to the player; the audio subsystem plays a matching UI cue. */
UENUM(BlueprintType)
enum class EMeridianFeedbackKind : uint8
{
	/** Neutral information; no UI cue. */
	Info,
	/** Progress: objective or quest completed, something unlocked. */
	Positive,
	/** Something was refused ("Not yet", a locked gate); a soft cue, never punishing. */
	Refusal,
	/** Progress was saved. */
	Saved
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FMeridianFeedbackEvent, const FText&, Message, EMeridianFeedbackKind, Kind);

/**
 * Short player-facing messages ("The gate has no power.", "Memory Vision unlocked", "Saved").
 * The HUD shows the active ones; History keeps every message of the session for tests and autoplay.
 */
UCLASS()
class MERIDIAN_API UMeridianFeedbackSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Meridian|Feedback")
	void PushMessage(const FText& InMessage, EMeridianFeedbackKind Kind = EMeridianFeedbackKind::Info, float Seconds = 4.0f);

	UFUNCTION(BlueprintPure, Category = "Meridian|Feedback")
	TArray<FText> GetActiveMessages() const;

	const TArray<FString>& GetHistory() const { return History; }

	UPROPERTY(BlueprintAssignable, Category = "Meridian|Feedback")
	FMeridianFeedbackEvent OnMessage;

private:
	struct FActiveMessage
	{
		FText Text;
		double ExpireTime = 0.0;
	};

	TArray<FActiveMessage> Active;
	TArray<FString> History;
};
