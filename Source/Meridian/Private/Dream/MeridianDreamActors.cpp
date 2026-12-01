#include "Dream/MeridianDreamActors.h"
#include "Ability/MeridianAbilityEvents.h"
#include "Audio/MeridianAudioSubsystem.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/MeridianGameplayTags.h"
#include "Engine/CollisionProfile.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "Game/MeridianFeedbackSubsystem.h"
#include "Meridian.h"
#include "Stealth/MeridianNetworkActors.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	void DreamMessage(const UObject* WorldContext, const FText& Message, EMeridianFeedbackKind Kind = EMeridianFeedbackKind::Info)
	{
		const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
		const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
		if (UMeridianFeedbackSubsystem* Feedback = GameInstance ? GameInstance->GetSubsystem<UMeridianFeedbackSubsystem>() : nullptr)
		{
			Feedback->PushMessage(Message, Kind);
		}
	}

	UMeridianDreamSubsystem* DreamSubsystem(const UObject* WorldContext)
	{
		UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
		return World ? World->GetSubsystem<UMeridianDreamSubsystem>() : nullptr;
	}

	FBox PlayerBoxAt(const ACharacter* Character, const FVector& Location)
	{
		const UCapsuleComponent* Capsule = Character ? Character->GetCapsuleComponent() : nullptr;
		return Capsule ? MeridianDream::PlayerBox(Location, Capsule->GetScaledCapsuleRadius(), Capsule->GetScaledCapsuleHalfHeight())
			: MeridianDream::PlayerBox(Location);
	}
}

// -------------------------------------------------------------------------------------------------
// Field, anchor, matter

AMeridianDreamField::AMeridianDreamField()
{
	PrimaryActorTick.bCanEverTick = false;
	Bounds = CreateDefaultSubobject<UBoxComponent>(TEXT("Bounds"));
	SetRootComponent(Bounds);
	Bounds->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Bounds->SetBoxExtent(FVector(500.0f));
}

bool AMeridianDreamField::Contains(const FVector& Location) const
{
	const FVector Local = GetActorTransform().InverseTransformPosition(Location);
	const FVector Extent = Bounds->GetUnscaledBoxExtent();
	return FMath::Abs(Local.X) <= Extent.X && FMath::Abs(Local.Y) <= Extent.Y && FMath::Abs(Local.Z) <= Extent.Z;
}

AMeridianDreamAnchor::AMeridianDreamAnchor()
{
	Prompt.ActionText = NSLOCTEXT("Meridian", "Study", "Study");
	Prompt.TargetName = NSLOCTEXT("Meridian", "DreamAnchor", "Stable anchor");
}

bool AMeridianDreamAnchor::IsStandingOn(const FVector& PlayerLocation) const
{
	const FVector Centre = GetActorLocation();
	return FVector::Dist2D(Centre, PlayerLocation) <= StandRadius && FMath::Abs(PlayerLocation.Z - Centre.Z) <= 200.0f;
}

AMeridianDreamMatter::AMeridianDreamMatter()
{
	PrimaryActorTick.bCanEverTick = false;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (Cube.Succeeded())
	{
		Mesh->SetStaticMesh(Cube.Object);
	}
}

void AMeridianDreamMatter::ApplyState(const FMeridianDreamFieldState& State)
{
	const bool bExists = MeridianDream::Exists(Rule, State);
	SetActorLocation(MeridianDream::LocationOf(Rule, State), false, nullptr, ETeleportType::TeleportPhysics);
	SetActorScale3D(Rule.Extent / 50.0f); // the engine cube is 100 cm across
	SetActorHiddenInGame(!bExists);
	SetActorEnableCollision(bExists);
}

// -------------------------------------------------------------------------------------------------
// Stones

AMeridianDreamResetStone::AMeridianDreamResetStone()
{
	Prompt.ActionText = NSLOCTEXT("Meridian", "Settle", "Settle");
	Prompt.TargetName = NSLOCTEXT("Meridian", "ResetStone", "Reset stone");
}

FMeridianResult AMeridianDreamResetStone::Interact_Implementation(AActor* Interactor)
{
	if (!CanInteract_Implementation(Interactor))
	{
		return FMeridianResult::Fail(EMeridianReason::InteractionRejected, GetName());
	}
	if (UMeridianDreamSubsystem* Dream = DreamSubsystem(this))
	{
		Dream->ResetField(FieldId);
	}
	MeridianNetwork::RecoverPlayer(this, ReturnLocation, ReturnYaw);
	DreamMessage(this, NSLOCTEXT("Meridian", "DreamReset", "The field settles back to how you found it."));
	return MeridianActions::ExecuteAll(Actions, Conditions, ConditionFailedMessage, this);
}

AMeridianDreamRuleStone::AMeridianDreamRuleStone()
{
	Prompt.ActionText = NSLOCTEXT("Meridian", "Restore", "Restore");
	Prompt.TargetName = NSLOCTEXT("Meridian", "RuleStone", "Rule stone");
}

FMeridianResult AMeridianDreamRuleStone::Interact_Implementation(AActor* Interactor)
{
	if (!CanInteract_Implementation(Interactor))
	{
		return FMeridianResult::Fail(EMeridianReason::InteractionRejected, GetName());
	}
	if (!MeridianActions::ConditionsPass(Conditions, this))
	{
		DreamMessage(this, ConditionFailedMessage, EMeridianFeedbackKind::Refusal);
		return FMeridianResult::Fail(EMeridianReason::InteractionRejected, TEXT("conditions not met"));
	}
	UMeridianDreamSubsystem* Dream = DreamSubsystem(this);
	const FMeridianDreamFieldState* Field = Dream ? Dream->GetField(FieldId) : nullptr;
	if (!Field)
	{
		return FMeridianResult::Fail(EMeridianReason::NotFound, FieldId.ToString());
	}
	const bool bSettled = (!bRequireGravity || Field->Gravity == RequiredGravity) && (!bRequireTime || Field->Time == RequiredTime);
	if (!bSettled)
	{
		DreamMessage(this, UnsettledMessage, EMeridianFeedbackKind::Refusal);
		return FMeridianResult::Fail(EMeridianReason::InteractionRejected, TEXT("field not in the remembered state"));
	}
	Dream->StabilizeField(FieldId);
	return MeridianActions::ExecuteAll(Actions, {}, FText::GetEmpty(), this);
}

// -------------------------------------------------------------------------------------------------
// Subsystem

void UMeridianDreamSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	for (TActorIterator<AMeridianDreamField> It(&InWorld); It; ++It)
	{
		FMeridianDreamFieldState State = It->Rules;
		MeridianDream::Reset(State);
		Fields.Add(It->FieldId, State);
		FieldActors.Add(*It);
	}
	for (TActorIterator<AMeridianDreamAnchor> It(&InWorld); It; ++It)
	{
		Anchors.Add(*It);
	}
	for (TActorIterator<AMeridianDreamMatter> It(&InWorld); It; ++It)
	{
		Matter.Add(*It);
	}
	for (const TPair<FName, FMeridianDreamFieldState>& Field : Fields)
	{
		ApplyMatter(Field.Key);
	}
	if (UMeridianAbilityEventSubsystem* Events = InWorld.GetSubsystem<UMeridianAbilityEventSubsystem>())
	{
		CheckHandle = Events->OnAbilityCheck.AddUObject(this, &UMeridianDreamSubsystem::HandleAbilityCheck);
		AbilityHandle = Events->OnAbilityUsed.AddUObject(this, &UMeridianDreamSubsystem::HandleWorldAbility);
	}
}

void UMeridianDreamSubsystem::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		if (UMeridianAbilityEventSubsystem* Events = World->GetSubsystem<UMeridianAbilityEventSubsystem>())
		{
			Events->OnAbilityCheck.Remove(CheckHandle);
			Events->OnAbilityUsed.Remove(AbilityHandle);
		}
	}
	Super::Deinitialize();
}

FName UMeridianDreamSubsystem::FieldAt(const FVector& Location) const
{
	for (const TWeakObjectPtr<AMeridianDreamField>& Field : FieldActors)
	{
		if (Field.IsValid() && Field->Contains(Location))
		{
			return Field->FieldId;
		}
	}
	return NAME_None;
}

AMeridianDreamAnchor* UMeridianDreamSubsystem::AnchorAt(const FVector& Location) const
{
	AMeridianDreamAnchor* Nearest = nullptr;
	for (const TWeakObjectPtr<AMeridianDreamAnchor>& Anchor : Anchors)
	{
		if (Anchor.IsValid() && Anchor->IsStandingOn(Location)
			&& (!Nearest || FVector::DistSquared(Anchor->GetActorLocation(), Location) < FVector::DistSquared(Nearest->GetActorLocation(), Location)))
		{
			Nearest = Anchor.Get();
		}
	}
	return Nearest;
}

FMeridianResult UMeridianDreamSubsystem::TryTurn(AActor* User, bool bApply, FText& OutRefusal)
{
	ACharacter* Character = Cast<ACharacter>(User);
	if (!Character)
	{
		return FMeridianResult::Fail(EMeridianReason::InvalidArgument, TEXT("no player"));
	}
	const FVector Location = Character->GetActorLocation();
	AMeridianDreamAnchor* Anchor = AnchorAt(Location);
	FMeridianDreamFieldState* Field = Anchor ? Fields.Find(Anchor->FieldId) : nullptr;
	if (!Anchor || !Field)
	{
		OutRefusal = FieldAt(Location).IsNone()
			? NSLOCTEXT("Meridian", "DreamNoField", "No dream rule holds here. Rules bend only inside a rule field.")
			: NSLOCTEXT("Meridian", "DreamNoAnchor", "Stand in a gold anchor ring to turn gravity, or at a time lens to turn time.");
		return FMeridianResult::Fail(EMeridianReason::AbilityRefusedHere, TEXT("not at an anchor"));
	}
	const FMeridianResult Allowed = MeridianDream::CanTurn(*Field, Anchor->Rule, OutRefusal);
	if (!Allowed.IsOk())
	{
		return Allowed;
	}

	// Geometry safety: never fill the player's space, pull the ground away or land them inside matter.
	FMeridianDreamFieldState After = *Field;
	MeridianDream::Turn(After, Anchor->Rule);
	const bool bCarried = Anchor->Rule == EMeridianDreamRule::Gravity;
	TArray<FMeridianDreamMatterRule> Rules;
	TArray<AMeridianDreamMatter*> Pieces;
	for (const TWeakObjectPtr<AMeridianDreamMatter>& Piece : Matter)
	{
		if (Piece.IsValid() && Piece->FieldId == Anchor->FieldId)
		{
			Rules.Add(Piece->Rule);
			Pieces.Add(Piece.Get());
		}
	}
	// Fixed ground under the player (a floor, an anchor slab) keeps them up whatever the matter does.
	bool bOtherGround = false;
	if (const UCapsuleComponent* Capsule = Character->GetCapsuleComponent())
	{
		FCollisionQueryParams Params(SCENE_QUERY_STAT(MeridianDreamGround), false, Character);
		for (AMeridianDreamMatter* Piece : Pieces)
		{
			Params.AddIgnoredActor(Piece);
		}
		FHitResult Hit;
		bOtherGround = GetWorld()->LineTraceSingleByChannel(Hit, Location, Location - FVector(0.0f, 0.0f, Capsule->GetScaledCapsuleHalfHeight() + 30.0f),
			ECC_Visibility, Params);
	}
	int32 Culprit = INDEX_NONE;
	const MeridianDream::EUnsafe Unsafe = MeridianDream::CheckChange(Rules, *Field, After, PlayerBoxAt(Character, Location),
		PlayerBoxAt(Character, bCarried ? Anchor->TwinLocation : Location), bOtherGround, Culprit);
	if (Unsafe != MeridianDream::EUnsafe::None)
	{
		const FText Name = Pieces.IsValidIndex(Culprit) ? Pieces[Culprit]->DisplayName : NSLOCTEXT("Meridian", "DreamSomething", "Something");
		switch (Unsafe)
		{
		case MeridianDream::EUnsafe::FillsPlayerSpace:
			OutRefusal = FText::Format(NSLOCTEXT("Meridian", "DreamFills", "{0} would appear where you stand. Step clear first."), Name);
			break;
		case MeridianDream::EUnsafe::RemovesGround:
			OutRefusal = FText::Format(NSLOCTEXT("Meridian", "DreamGround", "{0} is under your feet and would shift away. Step onto solid ground first."), Name);
			break;
		default:
			OutRefusal = FText::Format(NSLOCTEXT("Meridian", "DreamLanding", "{0} blocks your landing. Change the field first."), Name);
			break;
		}
		return FMeridianResult::Fail(EMeridianReason::DreamChangeUnsafe, Name.ToString());
	}
	if (!bApply)
	{
		return FMeridianResult::Ok();
	}

	*Field = After;
	ApplyMatter(Anchor->FieldId);
	if (bCarried)
	{
		MeridianNetwork::RecoverPlayer(this, Anchor->TwinLocation, Anchor->TwinYaw);
	}
	UGameInstance* GameInstance = GetWorld()->GetGameInstance();
	if (UMeridianAudioSubsystem* Audio = GameInstance ? GameInstance->GetSubsystem<UMeridianAudioSubsystem>() : nullptr)
	{
		Audio->PlayOneShot(Anchor->TurnSound, EMeridianAudioBus::Sfx);
	}
	const FText State = MeridianDream::Describe(*Field);
	DreamMessage(this, Anchor->TurnMessage.IsEmpty() ? State : FText::Format(NSLOCTEXT("Meridian", "DreamTurned", "{0} {1}"), Anchor->TurnMessage, State));
	UE_LOG(LogMeridian, Log, TEXT("Dream: %s turned at %s -> %s"), *Anchor->FieldId.ToString(), *Anchor->GetName(), *MeridianDream::Describe(*Field).ToString());
	return FMeridianResult::Ok();
}

void UMeridianDreamSubsystem::ResetField(FName FieldId)
{
	if (FMeridianDreamFieldState* Field = Fields.Find(FieldId))
	{
		MeridianDream::Reset(*Field);
		ApplyMatter(FieldId);
	}
}

void UMeridianDreamSubsystem::StabilizeField(FName FieldId)
{
	if (FMeridianDreamFieldState* Field = Fields.Find(FieldId))
	{
		Field->bStabilized = true;
		UE_LOG(LogMeridian, Log, TEXT("Dream: %s stabilised"), *FieldId.ToString());
	}
}

void UMeridianDreamSubsystem::ApplyMatter(FName FieldId)
{
	const FMeridianDreamFieldState* Field = Fields.Find(FieldId);
	if (!Field)
	{
		return;
	}
	for (const TWeakObjectPtr<AMeridianDreamMatter>& Piece : Matter)
	{
		if (Piece.IsValid() && Piece->FieldId == FieldId)
		{
			Piece->ApplyState(*Field);
		}
	}
}

void UMeridianDreamSubsystem::HandleAbilityCheck(FMeridianWorldAbilityQuery& Query)
{
	if (Query.bRefused || Query.AbilityId != MeridianTags::Ability_DreamRules)
	{
		return;
	}
	FText Refusal;
	if (!TryTurn(Query.User, false, Refusal).IsOk())
	{
		Query.bRefused = true;
		Query.Refusal = Refusal;
	}
}

void UMeridianDreamSubsystem::HandleWorldAbility(FGameplayTag AbilityId, AActor* User, AActor* Target)
{
	if (AbilityId == MeridianTags::Ability_DreamRules)
	{
		FText Refusal;
		TryTurn(User, true, Refusal);
	}
}

// -------------------------------------------------------------------------------------------------
// Sentinel

bool AMeridianDreamSentinel::IsDormant() const
{
	if (Super::IsDormant())
	{
		return true;
	}
	const UMeridianDreamSubsystem* Dream = GetWorld() ? GetWorld()->GetSubsystem<UMeridianDreamSubsystem>() : nullptr;
	const FMeridianDreamFieldState* Field = Dream ? Dream->GetField(FieldId) : nullptr;
	return Field && Field->Time != ExistsIn;
}
