#include "Game/MeridianCharacter.h"
#include "Ability/MeridianAbilityComponent.h"
#include "Ability/MeridianAbilityEvents.h"
#include "Ability/MeridianAbilityDefinition.h"
#include "Audio/MeridianAudioSubsystem.h"
#include "UI/MeridianMenuSubsystem.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Core/MeridianProfileAccess.h"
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
	SafeLocationTimer += DeltaSeconds;
	if (SafeLocationTimer >= 0.5f && GetCharacterMovement()->IsMovingOnGround())
	{
		SafeLocationTimer = 0.0f;
		LastSafeLocation = GetActorLocation();
	}
}

void AMeridianCharacter::FellOutOfWorld(const UDamageType& DamageType)
{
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
	Input->BindAction(Config->Look, ETriggerEvent::Triggered, this, &AMeridianCharacter::HandleLook);
	Input->BindAction(Config->Jump, ETriggerEvent::Started, this, &ACharacter::Jump);
	Input->BindAction(Config->Jump, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
	Input->BindAction(Config->Interact, ETriggerEvent::Started, this, &AMeridianCharacter::HandleInteract);
	Input->BindAction(Config->UseAbility, ETriggerEvent::Started, this, &AMeridianCharacter::HandleAbility);
	Input->BindAction(Config->Save, ETriggerEvent::Started, this, &AMeridianCharacter::HandleQuickSave);
	Input->BindAction(Config->Pause, ETriggerEvent::Started, this, &AMeridianCharacter::HandlePause);
	for (int32 Index = 0; Index < Config->DialogueChoices.Num(); ++Index)
	{
		Input->BindAction(Config->DialogueChoices[Index], ETriggerEvent::Started, this, &AMeridianCharacter::HandleChoice, Index);
	}
}

void AMeridianCharacter::HandleMove(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	if (!Controller)
	{
		return;
	}
	const FRotator Yaw(0.0f, Controller->GetControlRotation().Yaw, 0.0f);
	AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::X), Axis.Y);
	AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), Axis.X);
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
	Interaction->UpdateFocus();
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
