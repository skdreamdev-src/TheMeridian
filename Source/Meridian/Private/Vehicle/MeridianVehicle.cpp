#include "Vehicle/MeridianVehicle.h"
#include "Audio/MeridianAudioSubsystem.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/MeridianProfileAccess.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Game/MeridianCharacter.h"
#include "Game/MeridianControls.h"
#include "Game/MeridianFeedbackSubsystem.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Meridian.h"
#include "Save/MeridianSaveTypes.h"

namespace
{
	UMeridianFeedbackSubsystem* VehicleFeedback(const AActor* Actor)
	{
		const UGameInstance* GameInstance = Actor ? Actor->GetGameInstance() : nullptr;
		return GameInstance ? GameInstance->GetSubsystem<UMeridianFeedbackSubsystem>() : nullptr;
	}

	/**
	 * Seconds to blend the view between the character and the vehicle: a short blend when they are close (stepping into
	 * the submersible beside it), a cut when they are far apart (the cab on the snow pass, the observatory airlock), so the
	 * camera never sweeps across the map and interaction never looks from the old view.
	 */
	float ViewBlendSeconds(const FVector& From, const FVector& To)
	{
		return FVector::Dist(From, To) < 1500.0f ? 0.4f : 0.0f;
	}

	/** The display name of the key the player has on Slot ("W", "Space"). */
	FText KeyName(const AActor* Context, const TCHAR* Slot)
	{
		const FMeridianSaveData* Profile = MeridianProfile::GetActive(Context);
		const FMeridianControlSettings Controls = Profile ? Profile->Settings.Controls : FMeridianControlSettings();
		return MeridianControls::KeyFor(Controls, Slot).GetDisplayName();
	}
}

// -------------------------------------------------------------------------------------------------
// Vehicle

AMeridianVehicle::AMeridianVehicle()
{
	PrimaryActorTick.bCanEverTick = true;
	Prompt.ActionText = NSLOCTEXT("Meridian", "Board", "Board");

	// The hull is scaled to its graybox size; the camera must not inherit that scale.
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(Mesh);
	CameraBoom->SetUsingAbsoluteScale(true);
	CameraBoom->TargetArmLength = 900.0f;
	CameraBoom->SetRelativeRotation(FRotator(-15.0f, 0.0f, 0.0f));
	CameraBoom->SocketOffset = FVector(0.0f, 0.0f, 150.0f);
	CameraBoom->bUsePawnControlRotation = false;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 6.0f;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
}

void AMeridianVehicle::BeginPlay()
{
	Super::BeginPlay();
	HomeTransform = GetActorTransform();
}

FMeridianResult AMeridianVehicle::Interact_Implementation(AActor* Interactor)
{
	AMeridianCharacter* Character = Cast<AMeridianCharacter>(Interactor);
	if (!Character || IsOccupied() || Character->IsInVehicle())
	{
		return FMeridianResult::Fail(EMeridianReason::InteractionRejected, TEXT("vehicle occupied"));
	}
	const FMeridianResult Result = Super::Interact_Implementation(Interactor); // Actions, behind Conditions
	return Result.IsOk() ? Board(Character) : Result;
}

FMeridianResult AMeridianVehicle::Board(AMeridianCharacter* Character)
{
	if (!Character || IsOccupied() || Character->IsInVehicle())
	{
		return FMeridianResult::Fail(EMeridianReason::InteractionRejected, TEXT("cannot board"));
	}
	Driver = Character;
	PilotMove = FVector2D::ZeroVector;
	PilotVertical = 0.0f;
	const FVector Boarding = Character->GetActorLocation(); // before the character is tucked inside
	Character->EnterVehicle(this);
	OnBoarded(); // a vehicle may move to its start (the cab on its line) before the view arrives
	if (APlayerController* Controller = Cast<APlayerController>(Character->GetController()))
	{
		Controller->SetViewTargetWithBlend(this, ViewBlendSeconds(Boarding, GetActorLocation()));
	}
	const FText Message = !BoardMessage.IsEmpty() ? BoardMessage : DefaultBoardMessage();
	if (UMeridianFeedbackSubsystem* Feedback = VehicleFeedback(this); Feedback && !Message.IsEmpty())
	{
		Feedback->PushMessage(Message, EMeridianFeedbackKind::Info, 7.0f);
	}
	UE_LOG(LogMeridian, Log, TEXT("Vehicle: boarded %s"), *GetName());
	return FMeridianResult::Ok();
}

void AMeridianVehicle::Disembark(const FVector& Location, float Yaw)
{
	AMeridianCharacter* Character = Driver.Get();
	Driver.Reset();
	PilotMove = FVector2D::ZeroVector;
	PilotVertical = 0.0f;
	if (!Character)
	{
		return;
	}
	const FVector From = GetActorLocation();
	Character->LeaveVehicle(Location, Yaw);
	if (APlayerController* Controller = Cast<APlayerController>(Character->GetController()))
	{
		Controller->SetViewTargetWithBlend(Character, ViewBlendSeconds(From, Location));
	}
	UE_LOG(LogMeridian, Log, TEXT("Vehicle: left %s"), *GetName());
}

bool AMeridianVehicle::IsAssistOn() const
{
	const FMeridianSaveData* Profile = MeridianProfile::GetActive(this);
	return Profile && Profile->Settings.Accessibility.bVehicleAssist;
}

void AMeridianVehicle::Notify(const FText& Message, double& NextAllowed, float CooldownSeconds)
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (Message.IsEmpty() || Now < NextAllowed)
	{
		return;
	}
	NextAllowed = Now + CooldownSeconds;
	if (UMeridianFeedbackSubsystem* Feedback = VehicleFeedback(this))
	{
		Feedback->PushMessage(Message, EMeridianFeedbackKind::Info, 5.0f);
	}
}

void AMeridianVehicle::PlayCue(const TSoftObjectPtr<USoundBase>& Sound) const
{
	const UGameInstance* GameInstance = GetGameInstance();
	if (UMeridianAudioSubsystem* Audio = GameInstance && !Sound.IsNull() ? GameInstance->GetSubsystem<UMeridianAudioSubsystem>() : nullptr)
	{
		Audio->PlayOneShot(Sound, EMeridianAudioBus::Vehicle);
	}
}

// -------------------------------------------------------------------------------------------------
// Submersible

AMeridianSubmersible::AMeridianSubmersible()
{
	Prompt.TargetName = NSLOCTEXT("Meridian", "Submersible", "Submersible");
}

void AMeridianSubmersible::OnBoarded()
{
	HandlingState = FMeridianSubmersibleState();
	HandlingState.Yaw = GetActorRotation().Yaw;
	AssistWaypoint = 0;
}

FText AMeridianSubmersible::DefaultBoardMessage() const
{
	return IsAssistOn()
		? NSLOCTEXT("Meridian", "SubBoardAssist", "You take the pilot's seat. Vehicle assist flies the canyon route; watch the walls go by.")
		: FText::Format(NSLOCTEXT("Meridian", "SubBoard", "You take the pilot's seat. {0}/{1}: throttle and brake. {2}/{3}: turn. {4}: rise. {5}: sink. Find the observatory airlock at the bottom of the canyon."),
			KeyName(this, TEXT("MoveForward")), KeyName(this, TEXT("MoveBack")), KeyName(this, TEXT("MoveLeft")), KeyName(this, TEXT("MoveRight")),
			KeyName(this, TEXT("Jump")), KeyName(this, TEXT("Descend")));
}

void AMeridianSubmersible::TeleportHull(const FVector& Location, float Yaw)
{
	SetActorLocationAndRotation(Location, FRotator(0.0f, Yaw, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
	HandlingState = FMeridianSubmersibleState();
	HandlingState.Yaw = Yaw;
}

void AMeridianSubmersible::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!IsOccupied())
	{
		return;
	}

	FMeridianPilotInput Input;
	if (IsAssistOn() && AssistRoute.Num() > 0)
	{
		AssistWaypoint = FMath::Clamp(AssistWaypoint, 0, AssistRoute.Num() - 1);
		if (AssistWaypoint < AssistRoute.Num() - 1 && FVector::Dist(GetActorLocation(), AssistRoute[AssistWaypoint]) < 150.0f)
		{
			++AssistWaypoint;
		}
		Input = MeridianSubmersible::Autopilot(GetActorLocation(), HandlingState, AssistRoute[AssistWaypoint], Handling);
	}
	else
	{
		Input.Throttle = PilotMove.Y;
		Input.Turn = PilotMove.X;
		Input.Vertical = PilotVertical;
	}

	const FVector Delta = MeridianSubmersible::Step(HandlingState, Input, Handling, DeltaSeconds);
	SetActorRotation(FRotator(0.0f, HandlingState.Yaw, 0.0f));

	FVector Target = GetActorLocation() + Delta;
	if (Target.Z > CeilingZ)
	{
		Target.Z = CeilingZ;
		HandlingState.VerticalSpeed = FMath::Min(HandlingState.VerticalSpeed, 0.0f);
	}
	if (!TetherAnchor.IsNearlyZero() && MeridianSubmersible::ClampToTether(Target, TetherAnchor, Handling.TetherLengthCm))
	{
		HandlingState.Speed *= 0.5f;
		const double Before = NextTetherMessage;
		Notify(NSLOCTEXT("Meridian", "SubTether", "The tether is at full length: the winch will not pay out more cable. Turn back toward the canyon."), NextTetherMessage, 4.0f);
		TetherStops += NextTetherMessage != Before ? 1 : 0;
	}

	FHitResult Hit;
	FVector Move = Target - GetActorLocation();
	AddActorWorldOffset(Move, true, &Hit, ETeleportType::None);
	if (Hit.bStartPenetrating)
	{
		// Turning a long hull beside rock can leave it touching: ease it out along the contact normal, then move.
		AddActorWorldOffset(Hit.Normal * (Hit.PenetrationDepth + 2.0f), false);
		AddActorWorldOffset(Move, true, &Hit);
	}
	if (Hit.bBlockingHit && !Hit.bStartPenetrating)
	{
		// A scrape slows the hull and slides it along the rock; it never breaks it.
		HandlingState.Speed *= 0.4f;
		HandlingState.VerticalSpeed *= 0.4f;
		const double Before = NextScrapeMessage;
		Notify(NSLOCTEXT("Meridian", "SubScrape", "The hull scrapes rock. The lamps shudder, the seals hold. Ease off and steer clear."), NextScrapeMessage, 2.5f);
		if (NextScrapeMessage != Before)
		{
			UE_LOG(LogMeridian, Log, TEXT("Vehicle: %s scraped %s at (%.0f, %.0f, %.0f)%s"), *GetName(), Hit.GetActor() ? *Hit.GetActor()->GetActorNameOrLabel() : TEXT("?"),
				GetActorLocation().X, GetActorLocation().Y, GetActorLocation().Z, IsAssistOn() ? TEXT(" (assist)") : TEXT(""));
			++Scrapes;
			PlayCue(ScrapeSound);
		}
		AddActorWorldOffset(FVector::VectorPlaneProject(Move * (1.0f - Hit.Time), Hit.Normal), true);
	}

	if (!DockLocation.IsNearlyZero() && FVector::Dist(GetActorLocation(), DockLocation) <= DockRadius)
	{
		Dock();
	}
}

void AMeridianSubmersible::Dock()
{
	++Dockings;
	UE_LOG(LogMeridian, Log, TEXT("Vehicle: %s docked (%d)"), *GetName(), Dockings);
	Disembark(ExitLocation, ExitYaw);
	MeridianActions::ExecuteAll(DockActions, {}, FText::GetEmpty(), this);
	// The winch hauls the empty hull back up to the canyon lip, ready for the next dive.
	SetActorTransform(HomeTransform, false, nullptr, ETeleportType::TeleportPhysics);
	HandlingState = FMeridianSubmersibleState();
	HandlingState.Yaw = HomeTransform.Rotator().Yaw;
	AssistWaypoint = 0;
}

FText AMeridianSubmersible::GetStatusText() const
{
	const float Depth = FMath::Max(0.0f, (CeilingZ - GetActorLocation().Z) / 100.0f);
	const float Tether = TetherAnchor.IsNearlyZero() || Handling.TetherLengthCm <= 0.0f ? 0.0f
		: FVector::Dist(GetActorLocation(), TetherAnchor) / Handling.TetherLengthCm * 100.0f;
	return FText::Format(NSLOCTEXT("Meridian", "SubStatus", "Submersible: depth {0} m, {1} m/s, tether {2}% paid out{3}"),
		FText::AsNumber(FMath::RoundToInt(Depth)), FText::AsNumber(FMath::RoundToInt(FMath::Abs(HandlingState.Speed) / 100.0f)),
		FText::AsNumber(FMath::RoundToInt(Tether)), IsAssistOn() ? NSLOCTEXT("Meridian", "AssistTag", " (assist)") : FText::GetEmpty());
}

// -------------------------------------------------------------------------------------------------
// Train cab

AMeridianTrainCab::AMeridianTrainCab()
{
	Prompt.ActionText = NSLOCTEXT("Meridian", "TakeControls", "Take the controls");
	Prompt.TargetName = NSLOCTEXT("Meridian", "TrainCab", "Locomotive cab");
	CameraBoom->TargetArmLength = 1400.0f;
	CameraBoom->SetRelativeRotation(FRotator(-12.0f, 0.0f, 0.0f));
}

void AMeridianTrainCab::PlaceOnLine()
{
	const FVector Direction = LineDirection.GetSafeNormal();
	SetActorLocationAndRotation(LineStart + Direction * DriveState.PositionMetres * 100.0f, FRotator(0.0f, Direction.Rotation().Yaw, 0.0f));
}

void AMeridianTrainCab::OnBoarded()
{
	DriveState = FMeridianTrainDriveState();
	PlaceOnLine();
}

FText AMeridianTrainCab::DefaultBoardMessage() const
{
	return IsAssistOn()
		? NSLOCTEXT("Meridian", "CabBoardAssist", "You take the cab. Vehicle assist drives the snow pass; Mara reads out the signs.")
		: FText::Format(NSLOCTEXT("Meridian", "CabBoard", "You take the cab. {0}: power. {1}: brake. Watch the limit signs, and stop with the cab at the station platform."),
			KeyName(this, TEXT("MoveForward")), KeyName(this, TEXT("MoveBack")));
}

void AMeridianTrainCab::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!IsOccupied())
	{
		return;
	}
	float Throttle = FMath::Max(PilotMove.Y, 0.0f);
	float Brake = FMath::Max(-PilotMove.Y, 0.0f);
	if (IsAssistOn())
	{
		MeridianTrainDrive::Assist(DriveState, Drive, Throttle, Brake);
	}
	const EMeridianTrainDriveEvent Event = MeridianTrainDrive::Step(DriveState, Throttle, Brake, Drive, DeltaSeconds);
	PlaceOnLine();
	UMeridianFeedbackSubsystem* Feedback = VehicleFeedback(this);
	switch (Event)
	{
	case EMeridianTrainDriveEvent::LimitAhead:
		if (Feedback && !LimitMessage.IsEmpty()) { Feedback->PushMessage(LimitMessage, EMeridianFeedbackKind::Info, 5.0f); }
		break;
	case EMeridianTrainDriveEvent::WheelSlip:
		if (Feedback && !WheelSlipMessage.IsEmpty()) { Feedback->PushMessage(WheelSlipMessage, EMeridianFeedbackKind::Refusal, 6.0f); }
		PlayCue(BrakeSound);
		break;
	case EMeridianTrainDriveEvent::Overshot:
		if (Feedback && !OvershootMessage.IsEmpty()) { Feedback->PushMessage(OvershootMessage, EMeridianFeedbackKind::Info, 6.0f); }
		break;
	case EMeridianTrainDriveEvent::Arrived:
		Arrive();
		break;
	case EMeridianTrainDriveEvent::None:
		break;
	}
}

void AMeridianTrainCab::Arrive()
{
	UE_LOG(LogMeridian, Log, TEXT("Vehicle: %s arrived (%d wheel slips)"), *GetName(), DriveState.WheelSlips);
	Disembark(ExitLocation, ExitYaw);
	MeridianActions::ExecuteAll(ArriveActions, {}, FText::GetEmpty(), this);
}

FText AMeridianTrainCab::GetStatusText() const
{
	const float Limit = MeridianTrainDrive::LimitAt(Drive, DriveState.PositionMetres);
	const float ToPlatform = (Drive.PlatformStartMetres + Drive.PlatformEndMetres) * 0.5f - DriveState.PositionMetres;
	FText Extra = FText::GetEmpty();
	if (DriveState.bEmergencyBrake)
	{
		Extra = NSLOCTEXT("Meridian", "CabEmergency", ", EMERGENCY BRAKE");
	}
	else if (MeridianTrainDrive::IsOnIce(Drive, DriveState.PositionMetres))
	{
		Extra = NSLOCTEXT("Meridian", "CabIce", ", ice: brakes weak");
	}
	return FText::Format(NSLOCTEXT("Meridian", "CabStatus", "Train: {0} km/h (limit {1}), platform in {2} m{3}{4}"),
		FText::AsNumber(FMath::RoundToInt(FMath::Abs(DriveState.SpeedKmh))), FText::AsNumber(FMath::RoundToInt(Limit)),
		FText::AsNumber(FMath::RoundToInt(ToPlatform)), Extra, IsAssistOn() ? NSLOCTEXT("Meridian", "AssistTag", " (assist)") : FText::GetEmpty());
}
