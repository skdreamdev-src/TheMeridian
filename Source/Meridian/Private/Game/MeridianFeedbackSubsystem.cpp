#include "Game/MeridianFeedbackSubsystem.h"
#include "Meridian.h"
#include "HAL/PlatformTime.h"

void UMeridianFeedbackSubsystem::PushMessage(const FText& Message, EMeridianFeedbackKind Kind, float Seconds)
{
	if (Message.IsEmpty())
	{
		return;
	}
	Active.Add({ Message, FPlatformTime::Seconds() + FMath::Max(0.5f, Seconds) });
	History.Add(Message.ToString());
	UE_LOG(LogMeridian, Log, TEXT("Feedback: %s"), *Message.ToString());
	OnMessage.Broadcast(Message, Kind);
}

TArray<FText> UMeridianFeedbackSubsystem::GetActiveMessages() const
{
	const double Now = FPlatformTime::Seconds();
	TArray<FText> Texts;
	for (const FActiveMessage& Entry : Active)
	{
		if (Entry.ExpireTime > Now)
		{
			Texts.Add(Entry.Text);
		}
	}
	return Texts;
}
