#include "Stealth/MeridianNetworkActors.h"
#include "Components/ShapeComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Game/MeridianCharacter.h"
#include "Game/MeridianFeedbackSubsystem.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Meridian.h"
#include "Stealth/MeridianSecurityDetector.h"
#include "Stealth/MeridianStealthSubsystem.h"

namespace
{
	void NetworkFeedback(const AActor* Actor, const FText& Message, EMeridianFeedbackKind Kind)
	{
		const UGameInstance* GameInstance = Actor ? Actor->GetGameInstance() : nullptr;
		if (UMeridianFeedbackSubsystem* Feedback = GameInstance ? GameInstance->GetSubsystem<UMeridianFeedbackSubsystem>() : nullptr)
		{
			Feedback->PushMessage(Message, Kind);
		}
	}

	double WorldNow(const AActor* Actor)
	{
		return Actor && Actor->GetWorld() ? Actor->GetWorld()->GetTimeSeconds() : 0.0;
	}
}

namespace MeridianNetwork
{
	void SetPowered(const TArray<TObjectPtr<AActor>>& Targets, bool bPowered)
	{
		for (AActor* Target : Targets)
		{
			if (IMeridianPowerable* Powerable = Cast<IMeridianPowerable>(Target))
			{
				Powerable->SetPowered(bPowered);
			}
		}
	}

	void RecoverPlayer(const UObject* WorldContext, const FVector& Location, float Yaw)
	{
		const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
		APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
		ACharacter* Character = Player ? Cast<ACharacter>(Player->GetPawn()) : nullptr;
		if (!Character)
		{
			return;
		}
		if (AMeridianCharacter* Wayfinder = Cast<AMeridianCharacter>(Character))
		{
			Wayfinder->ResetGravity(); // a recovery or a ride always lands you the right way up
		}
		Character->GetCharacterMovement()->StopMovementImmediately();
		Character->SetActorLocation(Location, false, nullptr, ETeleportType::TeleportPhysics);
		Player->SetControlRotation(FRotator(0.0f, Yaw, 0.0f));
	}
}

// -------------------------------------------------------------------------------------------------
// Signal node

AMeridianSignalNode::AMeridianSignalNode()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.1f;
	Prompt.ActionText = NSLOCTEXT("Meridian", "Examine", "Examine");
	Prompt.TargetName = NSLOCTEXT("Meridian", "SignalNode", "Signal node");
}

void AMeridianSignalNode::BeginPlay()
{
	Super::BeginPlay();
	if (UMeridianStealthSubsystem* Stealth = GetWorld()->GetSubsystem<UMeridianStealthSubsystem>())
	{
		Stealth->RegisterNode(this);
	}
}

void AMeridianSignalNode::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UMeridianStealthSubsystem* Stealth = GetWorld()->GetSubsystem<UMeridianStealthSubsystem>())
	{
		Stealth->UnregisterNode(this);
	}
	Super::EndPlay(Reason);
}

FText AMeridianSignalNode::GetEffectName() const
{
	switch (Node.Effect)
	{
	case EMeridianHijackEffect::CameraLoop: return NSLOCTEXT("Meridian", "CameraLoop", "Camera loop");
	case EMeridianHijackEffect::DoorUnlock: return NSLOCTEXT("Meridian", "DoorUnlock", "Door unlocked");
	case EMeridianHijackEffect::DroneReroute: return NSLOCTEXT("Meridian", "DroneReroute", "Drone rerouted");
	case EMeridianHijackEffect::Distraction: return NSLOCTEXT("Meridian", "Distraction", "Distraction broadcast");
	case EMeridianHijackEffect::PowerCut: return NSLOCTEXT("Meridian", "PowerCut", "Power cut");
	}
	return FText::GetEmpty();
}

bool AMeridianSignalNode::IsHijackActive() const
{
	return MeridianHijack::IsActive(Node, WorldNow(this));
}

float AMeridianSignalNode::GetHijackRemaining() const
{
	return MeridianHijack::GetRemaining(Node, WorldNow(this));
}

FMeridianResult AMeridianSignalNode::CanRespondToAbility(FGameplayTag AbilityId, FText& OutRefusal) const
{
	if (AbilityId != RespondsToAbility)
	{
		OutRefusal = NSLOCTEXT("Meridian", "NodeWrongAbility", "That does nothing to a network node.");
		return FMeridianResult::Fail(EMeridianReason::InteractionRejected, TEXT("wrong ability"));
	}
	const FMeridianResult Check = MeridianHijack::CanHijack(Node, WorldNow(this));
	switch (Check.Reason)
	{
	case EMeridianReason::HijackNodeUnpowered:
		OutRefusal = NSLOCTEXT("Meridian", "NodeUnpowered", "No power reaches this node. Restore it at a junction first.");
		break;
	case EMeridianReason::HijackNodeIsolated:
		OutRefusal = NSLOCTEXT("Meridian", "NodeIsolated", "This node is on an isolated network. Find another way in.");
		break;
	case EMeridianReason::HijackAlreadyActive:
		OutRefusal = FText::Format(NSLOCTEXT("Meridian", "NodeActive", "{0}: {1} s left."), GetEffectName(),
			FText::AsNumber(FMath::CeilToInt(GetHijackRemaining())));
		break;
	default:
		break;
	}
	return Check;
}

FMeridianResult AMeridianSignalNode::HandleAbility(FGameplayTag AbilityId)
{
	const double Now = WorldNow(this);
	const FMeridianResult Hijacked = MeridianHijack::Hijack(Node, Now);
	if (!Hijacked.IsOk())
	{
		return Hijacked;
	}
	const float Duration = MeridianHijack::GetRemaining(Node, Now);
	for (AActor* Target : Targets)
	{
		switch (Node.Effect)
		{
		case EMeridianHijackEffect::CameraLoop:
		case EMeridianHijackEffect::DroneReroute:
			if (AMeridianSecurityDetector* Detector = Cast<AMeridianSecurityDetector>(Target))
			{
				Detector->Blind(Duration);
			}
			break;
		case EMeridianHijackEffect::Distraction:
			if (AMeridianSecurityDetector* Detector = Cast<AMeridianSecurityDetector>(Target))
			{
				Detector->Distract(GetActorLocation(), Duration);
			}
			break;
		case EMeridianHijackEffect::DoorUnlock:
			if (AMeridianDoor* Door = Cast<AMeridianDoor>(Target))
			{
				Door->OpenFor(Duration);
			}
			break;
		case EMeridianHijackEffect::PowerCut:
			break; // applied below, restored in EndEffect
		}
	}
	if (Node.Effect == EMeridianHijackEffect::PowerCut)
	{
		MeridianNetwork::SetPowered(Targets, false);
	}
	bEffectApplied = true;
	NetworkFeedback(this, FText::Format(NSLOCTEXT("Meridian", "Hijacked", "{0}: {1} s"), GetEffectName(), FText::AsNumber(FMath::RoundToInt(Duration))),
		EMeridianFeedbackKind::Info);
	UE_LOG(LogMeridian, Log, TEXT("Hijack: %s %s for %.0f s"), *GetName(), *GetEffectName().ToString(), Duration);
	return Super::HandleAbility(AbilityId); // AbilityActions (objectives)
}

void AMeridianSignalNode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bEffectApplied && !IsHijackActive())
	{
		EndEffect();
	}
}

void AMeridianSignalNode::EndEffect()
{
	bEffectApplied = false;
	if (Node.Effect == EMeridianHijackEffect::PowerCut)
	{
		MeridianNetwork::SetPowered(Targets, true);
	}
	NetworkFeedback(this, FText::Format(NSLOCTEXT("Meridian", "HijackEnded", "{0} ended."), GetEffectName()), EMeridianFeedbackKind::Info);
}

// -------------------------------------------------------------------------------------------------
// Door

AMeridianDoor::AMeridianDoor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.25f;
	Prompt.ActionText = NSLOCTEXT("Meridian", "Try", "Try");
	Prompt.TargetName = NSLOCTEXT("Meridian", "SecurityDoor", "Security door");
}

bool AMeridianDoor::CanInteract_Implementation(AActor* Interactor) const
{
	return !bOpen && Super::CanInteract_Implementation(Interactor);
}

void AMeridianDoor::OpenFor(float Seconds)
{
	CloseAt = Seconds > 0.0f ? WorldNow(this) + Seconds : 0.0;
	ApplyOpen(true);
}

void AMeridianDoor::Close()
{
	CloseAt = 0.0;
	ApplyOpen(false);
}

void AMeridianDoor::SetPowered(bool bInPowered)
{
	bPowered = bInPowered;
	if (!bPowered)
	{
		OpenFor(0.0f); // magnetic lock fails open while the power is down
	}
}

void AMeridianDoor::ApplyOpen(bool bInOpen)
{
	bOpen = bInOpen;
	Mesh->SetVisibility(!bOpen);
	Mesh->SetCollisionEnabled(bOpen ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
}

bool AMeridianDoor::PlayerInDoorway() const
{
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	const APawn* Pawn = Player ? Player->GetPawn() : nullptr;
	if (!Pawn)
	{
		return false;
	}
	const FBox Doorway = Mesh->Bounds.GetBox().ExpandBy(60.0f);
	return Doorway.IsInsideOrOn(Pawn->GetActorLocation());
}

void AMeridianDoor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bOpen && CloseAt > 0.0 && WorldNow(this) >= CloseAt && bPowered && !PlayerInDoorway())
	{
		Close(); // never closes on the player
	}
}

// -------------------------------------------------------------------------------------------------
// Power switch

FMeridianResult AMeridianPowerSwitch::Interact_Implementation(AActor* Interactor)
{
	if (!CanInteract_Implementation(Interactor))
	{
		return FMeridianResult::Fail(EMeridianReason::InteractionRejected, GetName());
	}
	bPowerOn = !bPowerOn;
	MeridianNetwork::SetPowered(PoweredTargets, bPowerOn);
	NetworkFeedback(this, bPowerOn ? NSLOCTEXT("Meridian", "PowerOn", "Power restored.") : NSLOCTEXT("Meridian", "PowerOff", "Power isolated."),
		EMeridianFeedbackKind::Info);
	return MeridianActions::ExecuteAll(Actions, Conditions, ConditionFailedMessage, this);
}

// -------------------------------------------------------------------------------------------------
// Hazard volume

AMeridianHazardVolume::AMeridianHazardVolume()
{
	Warning = NSLOCTEXT("Meridian", "HazardWarning", "Too dangerous while the power is on.");
	if (UShapeComponent* Shape = GetCollisionComponent())
	{
		Shape->SetCollisionProfileName(TEXT("Trigger"));
	}
}

void AMeridianHazardVolume::BeginPlay()
{
	Super::BeginPlay();
	OnActorBeginOverlap.AddDynamic(this, &AMeridianHazardVolume::HandleOverlap);
}

void AMeridianHazardVolume::HandleOverlap(AActor* OverlappedActor, AActor* OtherActor)
{
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	if (!bPowered || !Player || OtherActor != Player->GetPawn())
	{
		return;
	}
	++TriggerCount;
	NetworkFeedback(this, Warning, EMeridianFeedbackKind::Refusal);
	MeridianNetwork::RecoverPlayer(this, RecoveryLocation, RecoveryYaw);
}
