#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MeridianFeedbackSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMeridianFeedbackEvent, const FText&, Message);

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
	void PushMessage(const FText& Message, float Seconds = 4.0f);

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
