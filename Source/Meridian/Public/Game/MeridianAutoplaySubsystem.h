#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MeridianAutoplaySubsystem.generated.h"

class AActor;
class AMeridianCharacter;

/**
 * Vertical-slice smoke test that plays the real game (editor -game or a packaged build) with no GPU:
 *
 *   UnrealEditor-Cmd.exe Meridian.uproject -game -nullrhi -nosound -MeridianAutoplay -MeridianNewGame -MeridianSaveSlots=Autoplay
 *
 * It drives the real character through the graybox hub and Echoes maps (teleporting next to each target and
 * using the same interact/ability calls as the input bindings), checks every quest step, refusal, portal
 * travel, fall recovery and the final save, writes Saved/Autoplay/report.json and exits with code 0 (all
 * passed) or 1. Not compiled into Shipping builds; inert without -MeridianAutoplay.
 */
UCLASS()
class MERIDIAN_API UMeridianAutoplaySubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	enum class EStepStatus : uint8 { Running, Passed, Failed };

	struct FStep
	{
		FString Name;
		float TimeoutSeconds = 20.0f;
		/** Called every tick with the seconds since the step started; may set Note. */
		TFunction<EStepStatus(double Elapsed, FString& Note)> Run;
	};

	struct FStepResult
	{
		FString Name;
		bool bPassed = false;
		double Seconds = 0.0;
		FString Note;
	};

	bool Tick(float DeltaTime);
	void BuildSteps();
	void Finish(bool bPassed, const FString& Reason);

	// Helpers used by the steps.
	UWorld* GetGameWorld() const;
	AMeridianCharacter* GetPlayer() const;
	AActor* FindTagged(const TCHAR* Tag) const;
	bool IsMapLoaded(const TCHAR* ShortMapName) const;
	bool StandFacing(const TCHAR* Tag, FString& Note);
	bool TeleportInto(const TCHAR* Tag, FString& Note);
	bool ObjectiveDone(const TCHAR* QuestId, const TCHAR* ObjectiveId) const;
	bool QuestDone(const TCHAR* QuestId) const;
	bool SawMessage(const TCHAR* Fragment) const;

	/**
	 * Evidence capture (-MeridianCapture=<dir>, with rendering on): stills at chosen steps (UI included), video frames
	 * during chosen sequences, and captions.json pairing each file with its step. Inert without the switch.
	 */
	bool IsCapturing() const { return !CaptureDir.IsEmpty(); }
	void CaptureNow(const FString& Name);
	void TickCapture(const FStep& Step, float GameDelta, bool bPassed);

	TArray<FStep> Steps;
	TArray<FStepResult> Results;
	int32 StepIndex = 0;
	double StepStart = 0.0;
	/** Game seconds since the current step started (world delta time). */
	double StepGameElapsed = 0.0;
	double RunStart = 0.0;
	FString LastNote;
	bool bFinished = false;
	FString CaptureDir;
	double CaptureClock = 0.0;
	double LastCaptureFrame = -1.0;
	TMap<FString, int32> CaptureFrames;
	TArray<TPair<FString, FString>> Captions;
	FTSTicker::FDelegateHandle TickHandle;
};
