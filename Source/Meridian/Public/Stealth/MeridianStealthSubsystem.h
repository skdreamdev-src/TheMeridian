#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Stealth/MeridianStealthTypes.h"
#include "MeridianStealthSubsystem.generated.h"

class AMeridianSecurityDetector;
class AMeridianSignalNode;

/**
 * The map's security picture: the most alarmed detector (HUD readout) and active hijacks (HUD timers).
 * While any detector is alerted, world audio switches to the state's alert variant (UMeridianAudioSubsystem).
 */
UCLASS()
class MERIDIAN_API UMeridianStealthSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override
	{
		return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
	}
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	void RegisterDetector(AMeridianSecurityDetector* Detector);
	void UnregisterDetector(AMeridianSecurityDetector* Detector);
	void RegisterNode(AMeridianSignalNode* Node);
	void UnregisterNode(AMeridianSignalNode* Node);

	/** True when the map has any security (the HUD shows the readout only then). */
	bool HasSecurity() const { return Detectors.Num() > 0; }

	/** Highest alert state and suspicion across all detectors. */
	EMeridianAlertState GetHighestAlert(float& OutSuspicion) const;

	/** Every alert this map has raised (tests and autoplay). */
	int32 GetTotalAlerts() const;

	const TArray<TWeakObjectPtr<AMeridianSecurityDetector>>& GetDetectors() const { return Detectors; }
	const TArray<TWeakObjectPtr<AMeridianSignalNode>>& GetNodes() const { return Nodes; }

private:
	TArray<TWeakObjectPtr<AMeridianSecurityDetector>> Detectors;
	TArray<TWeakObjectPtr<AMeridianSignalNode>> Nodes;
	bool bAudioAlert = false;
};
