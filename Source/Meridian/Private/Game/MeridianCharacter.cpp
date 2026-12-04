#include "Game/MeridianCharacter.h"
#include "Ability/MeridianAbilityComponent.h"
#include "Ability/MeridianAbilityEvents.h"
#include "Ability/MeridianAbilityDefinition.h"
#include "Audio/MeridianAudioSubsystem.h"
#include "UI/MeridianMenuSubsystem.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Core/MeridianProfileAccess.h"
#include "Dive/MeridianDiveActors.h"
#include "Dream/MeridianGravityRoom.h"
#include "Engine/World.h"
#include "Game/MeridianControls.h"
#include "Vehicle/MeridianVehicle.h"
#include "EnhancedInputComponent.h"
#include "Game/MeridianDialogueSubsystem.h"
#include "Game/MeridianFeedbackSubsystem.h"
#include "Game/MeridianGameplayActions.h"
#include "Game/MeridianInputConfig.h"
#include "Game/MeridianInteractableActor.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputActionValue.h"
#include "Interaction/MeridianInteractionComponent.h"
#include "Inventory/MeridianInventoryComponent.h"
#include "Meridian.h"
#include "Save/MeridianSaveTypes.h"
#include "Engine/GameInstance.h"

namespace
{
	UMeridianFeedbackSubsystem* CharacterFeedback(const AActor* Actor)
	{
		const UGameInstance* GameInstance = Actor ? Actor->GetGameInstance() : nullptr;
		return GameInstance ? GameInstance->GetSubsystem<UMeridianFeedbackSubsystem>() : nullptr;
	}

	UMeridianAudioSubsystem* CharacterAudio(const AActor* Actor)
	{
		const UGameInstance* GameInstance = Actor ? Actor->GetGameInstance() : nullptr;
		return GameInstance ? GameInstance->GetSubsystem<UMeridianAudioSubsystem>() : nullptr;
	}
}

AMeridianCharacter::AMeridianCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	GetCapsuleComponent()->InitCapsuleSize(42.0f, 96.0f);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 540.0f, 0.0f);
	GetCharacterMovement()->JumpZVelocity = 520.0f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = 450.0f;
	// Swimming uses the flying mode (free 3D movement, no gravity) with the drag of water.
	GetCharacterMovement()->MaxFlySpeed = SwimSpeed;
	GetCharacterMovement()->BrakingDecelerationFlying = 600.0f;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 380.0f;
	CameraBoom->SocketOffset = FVector(0.0f, 45.0f, 60.0f);
	CameraBoom->bUsePawnControlRotation = true;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	Interaction = CreateDefaultSubobject<UMeridianInteractionComponent>(TEXT("Interaction"));
	Abilities = CreateDefaultSubobject<UMeridianAbilityComponent>(TEXT("Abilities"));
	Inventory = CreateDefaultSubobject<UMeridianInventoryComponent>(TEXT("Inventory"));
}

void AMeridianCharacter::BeginPlay()
{
	Super::BeginPlay();
	LastSafeLocation = GetActorLocation();
	Abilities->OnAbilityFailed.AddDynamic(this, &AMeridianCharacter::HandleAbilityFailed);
	ApplyAccessibilitySettings();
}

void AMeridianCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	// Landmarks near the player go on the Field Book's map (and stay there: the save keeps them).
	DiscoveryClock += DeltaSeconds;
	if (DiscoveryClock >= 0.5f && IsLocallyControlled())
	{
		DiscoveryClock = 0.0f;
		if (FMeridianSaveData* Profile = MeridianProfile::GetActive(this))
		{
			MeridianFieldBook::UpdateDiscovery(*GetWorld(), GetActorLocation(), *Profile);
		}
	}
	if (IsInVehicle())
	{
		return; // hidden inside the vehicle; it moves us
	}
	if (bSwimming)
	{
		TickSwimming();
	}
	SafeLocationTimer += DeltaSeconds;
	// Only ordinary ground is a safe place to come back to (never a ceiling walked under turned gravity).
	if (SafeLocationTimer >= 0.5f && GetCharacterMovement()->IsMovingOnGround() && !HasTurnedGravity())
	{
		SafeLocationTimer = 0.0f;
		LastSafeLocation = GetActorLocation();
	}
}

void AMeridianCharacter::FellOutOfWorld(const UDamageType& DamageType)
{
	ResetGravity();
	// Safe fall recovery (Echoes 1.1): return to the last solid ground instead of dying.
	SetActorLocation(LastSafeLocation + FVector(0.0f, 0.0f, 50.0f), false, nullptr, ETeleportType::ResetPhysics);
	GetCharacterMovement()->StopMovementImmediately();
	if (UMeridianFeedbackSubsystem* Feedback = CharacterFeedback(this))
	{
		Feedback->PushMessage(NSLOCTEXT("Meridian", "Recovered", "You recover your footing."));
	}
}

void AMeridianCharacter::ApplyAccessibilitySettings()
{
	const FMeridianSaveData* Profile = MeridianProfile::GetActive(this);
	const FMeridianAccessibilitySettings Settings = Profile ? Profile->Settings.Accessibility : FMeridianAccessibilitySettings();
	FollowCamera->PostProcessSettings.bOverride_MotionBlurAmount = true;
	FollowCamera->PostProcessSettings.MotionBlurAmount = Settings.bMotionBlur ? 0.5f : 0.0f;
}

void AMeridianCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!Input)
	{
		UE_LOG(LogMeridian, Error, TEXT("Character: Enhanced Input component missing; check DefaultInput.ini (DefaultInputComponentClass)."));
		return;
	}
	const UMeridianInputConfig* Config = UMeridianInputConfig::Get();
	Input->BindAction(Config->Move, ETriggerEvent::Triggered, this, &AMeridianCharacter::HandleMove);
	Input->BindAction(Config->Move, ETriggerEvent::Completed, this, &AMeridianCharacter::HandleMoveReleased);
	Input->BindAction(Config->Look, ETriggerEvent::Triggered, this, &AMeridianCharacter::HandleLook);
	Input->BindAction(Config->Jump, ETriggerEvent::Started, this, &AMeridianCharacter::HandleJumpPressed);
	Input->BindAction(Config->Jump, ETriggerEvent::Completed, this, &AMeridianCharacter::HandleJumpReleased);
	Input->BindAction(Config->Descend, ETriggerEvent::Started, this, &AMeridianCharacter::HandleDescendPressed);
	Input->BindAction(Config->Descend, ETriggerEvent::Completed, this, &AMeridianCharacter::HandleDescendReleased);
	Input->BindAction(Config->Interact, ETriggerEvent::Started, this, &AMeridianCharacter::HandleInteract);
	Input->BindAction(Config->UseAbility, ETriggerEvent::Started, this, &AMeridianCharacter::HandleAbility);
	Input->BindAction(Config->Save, ETriggerEvent::Started, this, &AMeridianCharacter::HandleQuickSave);
	Input->BindAction(Config->Pause, ETriggerEvent::Started, this, &AMeridianCharacter::HandlePause);
	Input->BindAction(Config->FieldBook, ETriggerEvent::Started, this, &AMeridianCharacter::HandleFieldBook);
	for (int32 Index = 0; Index < Config->DialogueChoices.Num(); ++Index)
	{
		Input->BindAction(Config->DialogueChoices[Index], ETriggerEvent::Started, this, &AMeridianCharacter::HandleChoice, Index);
	}
}

void AMeridianCharacter::HandleMove(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	if (AMeridianVehicle* Ride = Vehicle.Get())
	{
		Ride->SetPilotMove(Axis); // forward/back = throttle/brake, left/right = turn
		return;
	}
	if (!Controller)
	{
		return;
	}
	// Forward is the camera's yaw measured on the current floor, so walking stays intuitive on a ceiling.
	const FVector Gravity = GetCharacterMovement()->GetGravityDirection();
	const FRotator OnFloor = MeridianGravity::ToGravityRelative(Controller->GetControlRotation(), Gravity);
	const FRotator Yaw = MeridianGravity::ToWorld(FRotator(0.0f, OnFloor.Yaw, 0.0f), Gravity);
	AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::X), Axis.Y);
	AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), Axis.X);
}

void AMeridianCharacter::HandleMoveReleased(const FInputActionValue& Value)
{
	if (AMeridianVehicle* Ride = Vehicle.Get())
	{
		Ride->SetPilotMove(FVector2D::ZeroVector);
	}
}

void AMeridianCharacter::HandleJumpPressed()
{
	if (IsInVehicle() || bSwimming || TryStartSwimming())
	{
		SetVerticalInput(1.0f); // rise
		return;
	}
	Jump();
}

void AMeridianCharacter::HandleJumpReleased()
{
	if (VerticalInput > 0.0f)
	{
		SetVerticalInput(0.0f);
	}
	StopJumping();
}

void AMeridianCharacter::HandleDescendPressed()
{
	SetVerticalInput(-1.0f); // sink (swimming or driving); nothing on land
}

void AMeridianCharacter::HandleDescendReleased()
{
	if (VerticalInput < 0.0f)
	{
		SetVerticalInput(0.0f);
	}
}

void AMeridianCharacter::SetVerticalInput(float Value)
{
	VerticalInput = FMath::Clamp(Value, -1.0f, 1.0f);
	if (AMeridianVehicle* Ride = Vehicle.Get())
	{
		Ride->SetPilotVertical(VerticalInput);
	}
}

void AMeridianCharacter::EnterVehicle(AMeridianVehicle* InVehicle)
{
	bSwimming = false;
	VerticalInput = 0.0f;
	Vehicle = InVehicle;
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();
	SetActorEnableCollision(false);
	SetActorHiddenInGame(true);
	AttachToActor(InVehicle, FAttachmentTransformRules(EAttachmentRule::SnapToTarget, EAttachmentRule::KeepWorld, EAttachmentRule::KeepWorld, false));
}

void AMeridianCharacter::LeaveVehicle(const FVector& Location, float Yaw)
{
	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	Vehicle.Reset();
	VerticalInput = 0.0f;
	SetActorHiddenInGame(false);
	SetActorEnableCollision(true);
	ResetGravity();
	SetActorLocationAndRotation(Location, FRotator(0.0f, Yaw, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	if (Controller)
	{
		Controller->SetControlRotation(FRotator(0.0f, Yaw, 0.0f));
	}
	LastSafeLocation = Location;
}

void AMeridianCharacter::TurnGravity(const FVector& NewDown)
{
	const FVector Target = NewDown.GetSafeNormal();
	if (Target.IsNearlyZero() || Target.Equals(GravityTarget, 0.01f))
	{
		return;
	}
	GravityTarget = Target;
	GetCharacterMovement()->SetGravityDirection(GravityTarget);
	if (GetCharacterMovement()->IsMovingOnGround())
	{
		GetCharacterMovement()->SetMovementMode(MOVE_Falling); // step off the floor: you fall toward the new "down"
	}
}

void AMeridianCharacter::ResetGravity()
{
	GravityTarget = FVector::DownVector;
	if (!GetCharacterMovement()->GetGravityDirection().Equals(FVector::DownVector, 0.001f))
	{
		GetCharacterMovement()->SetGravityDirection(FVector::DownVector);
		bViewCut = true;
	}
}

bool AMeridianCharacter::TryStartSwimming()
{
	if (bSwimming || IsInVehicle())
	{
		return bSwimming;
	}
	const UMeridianDiveSubsystem* Dive = GetWorld()->GetSubsystem<UMeridianDiveSubsystem>();
	const AMeridianWaterVolume* Water = Dive ? Dive->WaterAt(GetActorLocation()) : nullptr;
	if (!Water || GetActorLocation().Z > Water->SurfaceZ)
	{
		return false; // not in open water: an ordinary jump
	}
	bSwimming = true;
	GetCharacterMovement()->MaxFlySpeed = SwimSpeed;
	GetCharacterMovement()->SetMovementMode(MOVE_Flying);
	if (!bToldHowToSwim)
	{
		bToldHowToSwim = true;
		if (UMeridianFeedbackSubsystem* Feedback = CharacterFeedback(this))
		{
			Feedback->PushMessage(NSLOCTEXT("Meridian", "SwimHowTo", "You kick off and swim. [Jump]: rise. [Descend]: sink. Sink onto the seabed to walk in the boots again."),
				EMeridianFeedbackKind::Info, 6.0f);
		}
	}
	return true;
}

void AMeridianCharacter::StopSwimming()
{
	if (!bSwimming)
	{
		return;
	}
	bSwimming = false;
	VerticalInput = 0.0f;
	GetCharacterMovement()->SetMovementMode(MOVE_Falling); // lands on the seabed (or a ledge) and walks
}

void AMeridianCharacter::TickSwimming()
{
	const UMeridianDiveSubsystem* Dive = GetWorld()->GetSubsystem<UMeridianDiveSubsystem>();
	const AMeridianWaterVolume* Water = Dive ? Dive->WaterAt(GetActorLocation()) : nullptr;
	if (!Water && Dive)
	{
		// A long frame can carry a rising swimmer a little above the surface: still swimming, back to the waterline.
		constexpr float Slack = 150.0f;
		Water = Dive->WaterAt(GetActorLocation() - FVector(0.0f, 0.0f, SwimSurfaceOffset + Slack));
		if (Water && GetActorLocation().Z > Water->SurfaceZ + Slack)
		{
			Water = nullptr;
		}
	}
	if (!Water)
	{
		StopSwimming(); // swam out through the edge of the water
		return;
	}
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	if (Movement->MovementMode != MOVE_Flying)
	{
		Movement->SetMovementMode(MOVE_Flying);
	}
	if (!FMath::IsNearlyZero(VerticalInput))
	{
		AddMovementInput(FVector::UpVector, VerticalInput);
	}

	// The surface: the swimmer floats with head and shoulders out (and breathes).
	const float SurfaceLimit = Water->SurfaceZ - SwimSurfaceOffset;
	FVector Location = GetActorLocation();
	if (Location.Z > SurfaceLimit)
	{
		Location.Z = SurfaceLimit;
		SetActorLocation(Location);
		Movement->Velocity.Z = FMath::Min(Movement->Velocity.Z, 0.0f);
	}
	if (Location.Z >= SurfaceLimit - 5.0f && !GetLastMovementInputVector().IsNearlyZero(0.1f) && TryClimbOut(Water->SurfaceZ))
	{
		return;
	}

	// Sinking onto the seabed puts the boots down.
	if (VerticalInput < 0.0f)
	{
		FHitResult Floor;
		const FCollisionQueryParams Params(SCENE_QUERY_STAT(MeridianSwimFloor), false, this);
		const float Reach = GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 15.0f;
		if (GetWorld()->LineTraceSingleByChannel(Floor, Location, Location - FVector(0.0f, 0.0f, Reach), ECC_Visibility, Params) && Floor.ImpactNormal.Z > 0.7f)
		{
			StopSwimming();
		}
	}
}

bool AMeridianCharacter::TryClimbOut(float SurfaceZ)
{
	// A ledge just ahead whose top is near the waterline (a dock edge, a jetty): haul out onto it.
	const FVector Location = GetActorLocation();
	const FVector Probe = Location + GetLastMovementInputVector().GetSafeNormal2D() * 90.0f; // where the swimmer is pushing
	const float Radius = GetCapsuleComponent()->GetScaledCapsuleRadius();
	const float HalfHeight = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(MeridianSwimLedge), false, this);
	FHitResult Ledge;
	if (!GetWorld()->LineTraceSingleByChannel(Ledge, Probe + FVector(0.0f, 0.0f, 250.0f), Probe - FVector(0.0f, 0.0f, 150.0f), ECC_Visibility, Params)
		|| Ledge.ImpactNormal.Z < 0.7f || Ledge.ImpactPoint.Z < SurfaceZ - 100.0f || Ledge.ImpactPoint.Z > SurfaceZ + 150.0f)
	{
		return false;
	}
	const FVector Stand = Ledge.ImpactPoint + FVector(0.0f, 0.0f, HalfHeight + 5.0f);
	if (GetWorld()->OverlapBlockingTestByChannel(Stand, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(Radius, HalfHeight), Params))
	{
		return false;
	}
	SetActorLocation(Stand, false, nullptr, ETeleportType::TeleportPhysics);
	StopSwimming();
	if (UMeridianFeedbackSubsystem* Feedback = CharacterFeedback(this))
	{
		Feedback->PushMessage(NSLOCTEXT("Meridian", "ClimbOut", "You haul yourself out of the water."), EMeridianFeedbackKind::Info, 3.0f);
	}
	return true;
}

void AMeridianCharacter::HandleLook(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	AddControllerYawInput(Axis.X);
	AddControllerPitchInput(Axis.Y);
}

void AMeridianCharacter::HandleInteract()
{
	InteractOrAdvance();
}

void AMeridianCharacter::HandleAbility()
{
	UseWorldAbility();
}

void AMeridianCharacter::HandlePause()
{
	if (UMeridianMenuSubsystem* Menu = GetGameInstance()->GetSubsystem<UMeridianMenuSubsystem>())
	{
		Menu->TogglePauseMenu();
	}
}

void AMeridianCharacter::HandleFieldBook()
{
	if (UMeridianMenuSubsystem* Menu = GetGameInstance()->GetSubsystem<UMeridianMenuSubsystem>())
	{
		Menu->ToggleFieldBook();
	}
}

void AMeridianCharacter::HandleQuickSave()
{
	FMeridianGameplayAction Save;
	Save.Type = EMeridianActionType::SaveGame;
	MeridianActions::ExecuteAll({ Save }, {}, FText::GetEmpty(), this);
}

void AMeridianCharacter::HandleChoice(int32 Index)
{
	if (UMeridianDialogueSubsystem* Dialogue = GetGameInstance()->GetSubsystem<UMeridianDialogueSubsystem>())
	{
		if (Dialogue->IsRunning())
		{
			Dialogue->ChooseIndex(Index);
		}
	}
}

FMeridianResult AMeridianCharacter::InteractOrAdvance()
{
	UMeridianDialogueSubsystem* Dialogue = GetGameInstance()->GetSubsystem<UMeridianDialogueSubsystem>();
	if (Dialogue && Dialogue->IsRunning())
	{
		if (Dialogue->GetAvailableChoices().Num() > 0)
		{
			return FMeridianResult::Fail(EMeridianReason::DialogueAwaitingChoice); // choose with 1-4 / D-pad
		}
		const FMeridianResult Advanced = Dialogue->Advance();
		if (Advanced.IsOk())
		{
			if (UMeridianAudioSubsystem* Audio = CharacterAudio(this))
			{
				Audio->PlayUiSound(EMeridianUiSound::Interact);
			}
		}
		return Advanced;
	}
	if (IsInVehicle())
	{
		return FMeridianResult::Fail(EMeridianReason::InteractionRejected, TEXT("at the controls of a vehicle"));
	}
	Interaction->UpdateFocus();
	// Whatever is around the player is found the moment they use something there, not only on the half-second sweep
	// (a quick visit could fall between two sweeps).
	if (FMeridianSaveData* Profile = MeridianProfile::GetActive(this))
	{
		MeridianFieldBook::UpdateDiscovery(*GetWorld(), GetActorLocation(), *Profile);
	}
	const FMeridianResult Result = Interaction->TryInteract();
	if (Result.IsOk())
	{
		// Refusals have their own cue (feedback kind Refusal), so the click only confirms success.
		if (UMeridianAudioSubsystem* Audio = CharacterAudio(this))
		{
			Audio->PlayUiSound(EMeridianUiSound::Interact);
		}
	}
	return Result;
}

const UMeridianAbilityDefinition* AMeridianCharacter::GetCurrentWorldAbility() const
{
	const FMeridianSaveData* Profile = MeridianProfile::GetActive(this);
	if (!Profile)
	{
		return nullptr;
	}
	for (const UMeridianAbilityDefinition* Definition : Abilities->Abilities)
	{
		if (Definition && Profile->Player.UnlockedAbilities.HasTagExact(Definition->AbilityId)
			&& Definition->UsableInWorlds.HasTagExact(Profile->Player.CurrentWorldId))
		{
			return Definition;
		}
	}
	return nullptr;
}

FMeridianResult AMeridianCharacter::UseWorldAbility()
{
	if (IsInVehicle())
	{
		if (UMeridianFeedbackSubsystem* Feedback = CharacterFeedback(this))
		{
			Feedback->PushMessage(NSLOCTEXT("Meridian", "NotWhileDriving", "Not from the controls."), EMeridianFeedbackKind::Refusal);
		}
		return FMeridianResult::Fail(EMeridianReason::AbilityRefusedHere, TEXT("driving"));
	}
	const UMeridianAbilityDefinition* Ability = GetCurrentWorldAbility();
	if (!Ability)
	{
		if (UMeridianFeedbackSubsystem* Feedback = CharacterFeedback(this))
		{
			Feedback->PushMessage(NSLOCTEXT("Meridian", "NoAbility", "No ability can be used here."));
		}
		return FMeridianResult::Fail(EMeridianReason::AbilityLocked, TEXT("no usable ability in this world"));
	}

	// Pressing again while the ability is active ends it early (e.g. leave a memory before it finishes).
	if (Abilities->IsAbilityActive(Ability->AbilityId))
	{
		return Abilities->CancelAbility(Ability->AbilityId);
	}

	Interaction->UpdateFocus();
	AActor* Target = Interaction->GetFocusedActor();
	if (const AMeridianInteractableActor* Responder = Cast<AMeridianInteractableActor>(Target))
	{
		FText Refusal;
		const FMeridianResult Ready = Responder->CanRespondToAbility(Ability->AbilityId, Refusal);
		if (!Ready.IsOk() && !Refusal.IsEmpty())
		{
			// The target explains why (e.g. an unpowered node); the ability is not spent.
			if (UMeridianFeedbackSubsystem* Feedback = CharacterFeedback(this))
			{
				Feedback->PushMessage(Refusal, EMeridianFeedbackKind::Refusal);
			}
			return Ready;
		}
	}
	if (UMeridianAbilityEventSubsystem* Events = GetWorld()->GetSubsystem<UMeridianAbilityEventSubsystem>())
	{
		FText Refusal;
		if (!Events->CanUse(Ability->AbilityId, this, Target, Refusal))
		{
			// A world system explains why the ability cannot work here (Dream Rules outside a rule field); not spent.
			if (UMeridianFeedbackSubsystem* Feedback = CharacterFeedback(this))
			{
				Feedback->PushMessage(Refusal, EMeridianFeedbackKind::Refusal);
			}
			return FMeridianResult::Fail(EMeridianReason::AbilityRefusedHere, Refusal.ToString());
		}
	}
	const FMeridianResult Result = Abilities->TryActivateAbility(Ability->AbilityId, Target);
	if (Result.IsOk())
	{
		if (UMeridianAudioSubsystem* Audio = CharacterAudio(this))
		{
			Audio->PlayOneShot(Ability->ActivateSound, EMeridianAudioBus::Sfx);
		}
		if (UMeridianAbilityEventSubsystem* Events = GetWorld()->GetSubsystem<UMeridianAbilityEventSubsystem>())
		{
			Events->Broadcast(Ability->AbilityId, this, Target); // untargeted effects (Spatial Echo's pulse) listen here
		}
		if (AMeridianInteractableActor* Interactable = Cast<AMeridianInteractableActor>(Target))
		{
			Interactable->HandleAbility(Ability->AbilityId);
		}
	}
	return Result;
}

void AMeridianCharacter::HandleAbilityFailed(FGameplayTag AbilityId, const FMeridianResult& Result)
{
	FText Message;
	switch (Result.Reason)
	{
	case EMeridianReason::AbilityTargetRequired:
	case EMeridianReason::AbilityInvalidTarget:
		Message = NSLOCTEXT("Meridian", "NoEcho", "Nothing here holds a memory.");
		break;
	case EMeridianReason::AbilityNoCharges:
		Message = NSLOCTEXT("Meridian", "NoCharges", "No charges left. Rest at a checkpoint to restore them.");
		break;
	case EMeridianReason::AbilityNotUsableInWorld:
		Message = NSLOCTEXT("Meridian", "NotHere", "That ability does not work in this world.");
		break;
	default:
		return; // cooldown and already-active presses need no message
	}
	if (UMeridianFeedbackSubsystem* Feedback = CharacterFeedback(this))
	{
		Feedback->PushMessage(Message); // Info: the ability's own fail cue plays instead of the generic refusal
	}
	const UMeridianAbilityDefinition* Ability = GetCurrentWorldAbility();
	UMeridianAudioSubsystem* Audio = CharacterAudio(this);
	if (Audio && Ability && Ability->AbilityId == AbilityId && !Ability->FailSound.IsNull())
	{
		Audio->PlayOneShot(Ability->FailSound, EMeridianAudioBus::Sfx);
	}
	else if (Audio)
	{
		Audio->PlayUiSound(EMeridianUiSound::Refuse);
	}
}
