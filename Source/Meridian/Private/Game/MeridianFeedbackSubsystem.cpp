#include "Game/MeridianFeedbackSubsystem.h"
#include "Core/MeridianProfileAccess.h"
#include "Game/MeridianControls.h"
#include "Meridian.h"
#include "Save/MeridianSaveTypes.h"
#include "HAL/PlatformTime.h"

void UMeridianFeedbackSubsystem::PushMessage(const FText& InMessage, EMeridianFeedbackKind Kind, float Seconds)
{
	if (InMessage.IsEmpty())
	{
		return;
	}
	// "[Ability]" in authored text becomes the player's key for it ("[Q]", or "[Y]" on a pad).
	const FMeridianSaveData* Profile = MeridianProfile::GetActive(this);
	const FText Message = MeridianControls::ResolvePrompts(InMessage, Profile ? Profile->Settings.Controls : FMeridianControlSettings(),
		MeridianControls::IsGamepadInUse(this));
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
