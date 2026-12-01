#pragma once

#include "CoreMinimal.h"
#include "Game/MeridianInteractableActor.h"
#include "Vehicle/MeridianVehicleTypes.h"
#include "MeridianVehicle.generated.h"

class AMeridianCharacter;
class UCameraComponent;
class USpringArmComponent;
class USoundBase;

/**
 * A vehicle the Wayfinder drives (02_Core_Gameplay_Systems.md §1: "vehicle-controlled"). The character stays the
 * player's pawn: boarding hides it inside the vehicle, the view moves to the vehicle's camera and the character's
 * controls are routed here (move = throttle/turn, jump/descend = rise/sink). Interacting with the vehicle runs its
 * Actions (with Conditions) and then boards it; a BoardVehicle action can board one from elsewhere (a lever).
 * Saving is refused while driving; the vehicle is never saved (it is back at its start on the next visit).
 */
UCLASS(Abstract)
class MERIDIAN_API AMeridianVehicle : public AMeridianInteractableActor
{
	GENERATED_BODY()

public:
	AMeridianVehicle();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Meridian")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Meridian")
	TObjectPtr<UCameraComponent> Camera;

	/** Shown when the driver takes the controls (how to drive it). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Vehicle")
	FText BoardMessage;

	virtual FMeridianResult Interact_Implementation(AActor* Interactor) override;

	/** Takes the player's character aboard (refused if it is already driving something). */
	FMeridianResult Board(AMeridianCharacter* Character);

	/** Puts the driver out at Location facing Yaw and gives the view back. */
	void Disembark(const FVector& Location, float Yaw);

	bool IsOccupied() const { return Driver.IsValid(); }
	AMeridianCharacter* GetDriver() const { return Driver.Get(); }

	/** Driver input, routed from the character's controls (the autoplay drives through these too). */
	void SetPilotMove(const FVector2D& Move) { PilotMove = Move; }
	void SetPilotVertical(float Value) { PilotVertical = FMath::Clamp(Value, -1.0f, 1.0f); }
	FVector2D GetPilotMove() const { return PilotMove; }

	/** The HUD line while driving ("Submersible: 12 m/s ..."). */
	virtual FText GetStatusText() const { return FText::GetEmpty(); }

	/** Vehicle assist (accessibility): the vehicle drives itself and the driver only watches. */
	bool IsAssistOn() const;

protected:
	virtual void BeginPlay() override;
	virtual void OnBoarded() {}
	/** Shown on boarding when BoardMessage is empty: the controls, with the player's current keys. */
	virtual FText DefaultBoardMessage() const { return FText::GetEmpty(); }

	/** Feedback with a per-message cooldown, so a scraping hull does not flood the screen. */
	void Notify(const FText& Message, double& NextAllowed, float CooldownSeconds = 3.0f);
	void PlayCue(const TSoftObjectPtr<USoundBase>& Sound) const;

	FVector2D PilotMove = FVector2D::ZeroVector;
	float PilotVertical = 0.0f;
	FTransform HomeTransform;

private:
	TWeakObjectPtr<AMeridianCharacter> Driver;
};

/**
 * The Deep Blue submersible (05_Project_Deep_Blue.md "Survival and vehicle systems"): piloted down the pressure
 * canyon with real collision (a scrape slows it, never breaks it), a winch tether it cannot pull past, and an
 * airlock it docks at. Vehicle assist flies the authored route by itself. The cabin is dry and pressurised:
 * no air drain or pressure limit while aboard.
 */
UCLASS()
class MERIDIAN_API AMeridianSubmersible : public AMeridianVehicle
{
	GENERATED_BODY()

public:
	AMeridianSubmersible();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Vehicle")
	FMeridianSubmersibleParams Handling;

	/** The winch the tether runs from (zero = no tether). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Vehicle")
	FVector TetherAnchor = FVector::ZeroVector;

	/** World Z the hull cannot rise above (the surface). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Vehicle")
	float CeilingZ = 0.0f;

	/** The airlock: within DockRadius of DockLocation the submersible docks, the pilot steps out at ExitLocation and DockActions run. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Vehicle")
	FVector DockLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Vehicle", meta = (ClampMin = "10"))
	float DockRadius = 300.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Vehicle")
	FVector ExitLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Vehicle")
	float ExitYaw = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Vehicle")
	TArray<FMeridianGameplayAction> DockActions;

	/** The route vehicle assist flies (ends at the dock). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Vehicle")
	TArray<FVector> AssistRoute;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Vehicle")
	TSoftObjectPtr<USoundBase> ScrapeSound;

	const FMeridianSubmersibleState& GetHandlingState() const { return HandlingState; }
	int32 GetScrapeCount() const { return Scrapes; }
	int32 GetTetherStops() const { return TetherStops; }
	int32 GetDockings() const { return Dockings; }

	/** For the autoplay (non-Shipping): move the empty or occupied hull, as a test harness would. */
	void TeleportHull(const FVector& Location, float Yaw);

	virtual FText GetStatusText() const override;

protected:
	virtual void Tick(float DeltaSeconds) override;
	virtual void OnBoarded() override;
	virtual FText DefaultBoardMessage() const override;

private:
	void Dock();

	FMeridianSubmersibleState HandlingState;
	int32 AssistWaypoint = 0;
	int32 Scrapes = 0;
	int32 TetherStops = 0;
	int32 Dockings = 0;
	double NextScrapeMessage = 0.0;
	double NextTetherMessage = 0.0;
};

/**
 * The Last Train's cab on the Snow Pass line (06_The_Last_Train_Home.md: "Snow Pass: weather, braking and route
 * planning"). Move forward = power, back = brake. A curve over the ice has a limit: too fast there and the wheels
 * slip, the emergency brake goes on and the train stops, nothing worse. Stopping with the cab at the platform
 * arrives (ArriveActions run and the driver steps down at ExitLocation); running past it, Mara backs the train up.
 * Vehicle assist drives the line by itself.
 */
UCLASS()
class MERIDIAN_API AMeridianTrainCab : public AMeridianVehicle
{
	GENERATED_BODY()

public:
	AMeridianTrainCab();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Train")
	FMeridianTrainDriveParams Drive;

	/** World location of the line's start and its unit direction (the cab moves along it, 1 m = 100 cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Train")
	FVector LineStart = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Train")
	FVector LineDirection = FVector::ForwardVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Train")
	FVector ExitLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Train")
	float ExitYaw = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Train")
	TArray<FMeridianGameplayAction> ArriveActions;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Train")
	FText LimitMessage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Train")
	FText WheelSlipMessage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Train")
	FText OvershootMessage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Train")
	TSoftObjectPtr<USoundBase> BrakeSound;

	const FMeridianTrainDriveState& GetDriveState() const { return DriveState; }

	virtual FText GetStatusText() const override;

protected:
	virtual void Tick(float DeltaSeconds) override;
	virtual void OnBoarded() override;
	virtual FText DefaultBoardMessage() const override;

private:
	void Arrive();
	void PlaceOnLine();

	FMeridianTrainDriveState DriveState;
	double NextMessage = 0.0;
};
