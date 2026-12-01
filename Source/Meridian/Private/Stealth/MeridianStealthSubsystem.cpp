#include "Stealth/MeridianStealthSubsystem.h"
#include "Audio/MeridianAudioSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Stealth/MeridianNetworkActors.h"
#include "Stealth/MeridianSecurityDetector.h"

void UMeridianStealthSubsystem::Deinitialize()
{
	if (bAudioAlert)
	{
		if (UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
		{
			GameInstance->GetSubsystem<UMeridianAudioSubsystem>()->SetSecurityAlert(false);
		}
	}
	Detectors.Reset();
	Nodes.Reset();
	Super::Deinitialize();
}

TStatId UMeridianStealthSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UMeridianStealthSubsystem, STATGROUP_Tickables);
}

void UMeridianStealthSubsystem::RegisterDetector(AMeridianSecurityDetector* Detector)
{
	Detectors.AddUnique(Detector);
}

void UMeridianStealthSubsystem::UnregisterDetector(AMeridianSecurityDetector* Detector)
{
	Detectors.Remove(Detector);
}

void UMeridianStealthSubsystem::RegisterNode(AMeridianSignalNode* Node)
{
	Nodes.AddUnique(Node);
}

void UMeridianStealthSubsystem::UnregisterNode(AMeridianSignalNode* Node)
{
	Nodes.Remove(Node);
}

EMeridianAlertState UMeridianStealthSubsystem::GetHighestAlert(float& OutSuspicion) const
{
	EMeridianAlertState Highest = EMeridianAlertState::Unaware;
	OutSuspicion = 0.0f;
	for (const TWeakObjectPtr<AMeridianSecurityDetector>& Detector : Detectors)
	{
		if (Detector.IsValid())
		{
			const FMeridianDetectorState& State = Detector->GetDetectorState();
			Highest = static_cast<EMeridianAlertState>(FMath::Max(static_cast<uint8>(Highest), static_cast<uint8>(State.State)));
			OutSuspicion = FMath::Max(OutSuspicion, State.Suspicion);
		}
	}
	return Highest;
}

int32 UMeridianStealthSubsystem::GetTotalAlerts() const
{
	int32 Total = 0;
	for (const TWeakObjectPtr<AMeridianSecurityDetector>& Detector : Detectors)
	{
		Total += Detector.IsValid() ? Detector->GetAlertCount() : 0;
	}
	return Total;
}

void UMeridianStealthSubsystem::Tick(float DeltaTime)
{
	float Suspicion = 0.0f;
	const bool bAlert = GetHighestAlert(Suspicion) == EMeridianAlertState::Alerted;
	if (bAlert != bAudioAlert)
	{
		bAudioAlert = bAlert;
		if (UGameInstance* GameInstance = GetWorld()->GetGameInstance())
		{
			GameInstance->GetSubsystem<UMeridianAudioSubsystem>()->SetSecurityAlert(bAlert);
		}
	}
}
