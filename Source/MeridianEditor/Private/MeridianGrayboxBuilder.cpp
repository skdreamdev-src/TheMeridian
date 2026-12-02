#include "MeridianGrayboxBuilder.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Components/BoxComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ShapeComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dialogue/MeridianDialogueDefinition.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Game/MeridianArrivalPoint.h"
#include "Game/MeridianGameMode.h"
#include "Game/MeridianInteractableActor.h"
#include "Game/MeridianObjectiveVolume.h"
#include "GameFramework/WorldSettings.h"
#include "Misc/PackageName.h"
#include "Quest/MeridianQuestDefinition.h"
#include "Dive/MeridianDiveActors.h"
#include "Dream/MeridianDreamActors.h"
#include "Ecology/MeridianWildlifeActors.h"
#include "House/MeridianHouseActors.h"
#include "Stealth/MeridianNetworkActors.h"
#include "Stealth/MeridianSecurityDetector.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

DEFINE_LOG_CATEGORY_STATIC(LogMeridianGraybox, Log, All);

namespace
{
	UStaticMesh* GrayboxCube()
	{
		return LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	}

	AActor* SpawnByClassPath(UWorld* World, const TCHAR* ClassPath, const FTransform& Transform)
	{
		UClass* Class = LoadClass<AActor>(nullptr, ClassPath);
		return Class ? World->SpawnActor<AActor>(Class, Transform) : nullptr;
	}

	void Label(AActor* Actor, const FString& Name)
	{
		if (Actor)
		{
			Actor->SetActorLabel(Name);
			Actor->Tags.AddUnique(FName(*Name));
		}
	}
}

FMeridianGrayboxBuilder::FMeridianGrayboxBuilder(const FString& MapPackage, float KillZ)
	: PackageName(MapPackage)
{
	// A fresh in-memory package: the map is regenerated from code and SavePackage overwrites the file.
	// (Never load the old map into it, or its actors would collide with the new world.)
	UPackage* Package = CreatePackage(*PackageName);
	Package->MarkAsFullyLoaded(); // contents come entirely from this builder, not from the file on disk
	World = UWorld::CreateWorld(EWorldType::Inactive, /*bInformEngineOfWorld*/ false, FName(*FPackageName::GetShortName(PackageName)), Package);
	World->SetFlags(RF_Public | RF_Standalone);

	AWorldSettings* Settings = World->GetWorldSettings();
	Settings->KillZ = KillZ;
	Settings->DefaultGameMode = AMeridianGameMode::StaticClass();
}

FMeridianGrayboxBuilder::~FMeridianGrayboxBuilder()
{
	if (World)
	{
		World->DestroyWorld(false);
		World = nullptr;
	}
}

void FMeridianGrayboxBuilder::Lighting()
{
	if (AActor* Sun = SpawnByClassPath(World, TEXT("/Script/Engine.DirectionalLight"), FTransform(FRotator(-50.0f, 35.0f, 0.0f), FVector(0, 0, 1000))))
	{
		if (UDirectionalLightComponent* Light = Sun->FindComponentByClass<UDirectionalLightComponent>())
		{
			Light->SetMobility(EComponentMobility::Movable);
			Light->SetIntensity(6.0f);
			Light->SetAtmosphereSunLight(true);
		}
		Label(Sun, TEXT("Sun"));
	}
	if (AActor* Sky = SpawnByClassPath(World, TEXT("/Script/Engine.SkyLight"), FTransform(FVector(0, 0, 1200))))
	{
		if (USkyLightComponent* SkyLight = Sky->FindComponentByClass<USkyLightComponent>())
		{
			SkyLight->SetMobility(EComponentMobility::Movable);
			SkyLight->bRealTimeCapture = true;
		}
		Label(Sky, TEXT("SkyLight"));
	}
	Label(SpawnByClassPath(World, TEXT("/Script/Engine.SkyAtmosphere"), FTransform::Identity), TEXT("SkyAtmosphere"));
	Label(SpawnByClassPath(World, TEXT("/Script/Engine.ExponentialHeightFog"), FTransform(FVector(0, 0, -200))), TEXT("HeightFog"));
}

AStaticMeshActor* FMeridianGrayboxBuilder::Box(const FString& Name, const FVector& Center, const FVector& Size, const FRotator& Rotation)
{
	AStaticMeshActor* Actor = World->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), FTransform(Rotation, Center, Size / 100.0f));
	UStaticMeshComponent* Mesh = Actor->GetStaticMeshComponent();
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetStaticMesh(GrayboxCube());
	Mesh->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	Actor->SetActorLabel(Name);
	return Actor;
}

AStaticMeshActor* FMeridianGrayboxBuilder::Mesh(const FString& Label, const FString& ContentPath, const FVector& Location, const FRotator& Rotation,
	const FVector& Scale)
{
	UStaticMesh* Asset = LoadObject<UStaticMesh>(nullptr, *(ContentPath + TEXT(".") + FPackageName::GetShortName(ContentPath)));
	if (!Asset)
	{
		UE_LOG(LogTemp, Error, TEXT("Graybox: mesh %s not found (run the mesh import)"), *ContentPath);
		return nullptr;
	}
	AStaticMeshActor* Actor = World->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), FTransform(Rotation, Location, Scale));
	UStaticMeshComponent* Component = Actor->GetStaticMeshComponent();
	Component->SetMobility(EComponentMobility::Movable);
	Component->SetStaticMesh(Asset);
	Component->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	Actor->SetActorLabel(Label);
	Actor->Tags.Add(FName(*Label));
	return Actor;
}

void FMeridianGrayboxBuilder::Stairs(const FString& Name, const FVector& Start, const FVector& Direction, float RunTotal, float RiseTotal, float Width)
{
	const int32 Steps = FMath::Max(1, FMath::CeilToInt(RiseTotal / 30.0f)); // 30 cm steps: below the 45 cm step-up limit
	const float Rise = RiseTotal / Steps;
	const float Run = RunTotal / Steps;
	const FVector Side = FVector::CrossProduct(Direction, FVector::UpVector).GetSafeNormal();
	for (int32 Index = 0; Index < Steps; ++Index)
	{
		const float Height = Rise * (Index + 1);
		const FVector Center = Start + Direction * (Run * (Index + 0.5f)) + FVector(0, 0, Height * 0.5f);
		const FVector Size = Direction.GetAbs() * Run + Side.GetAbs() * Width + FVector(0, 0, Height);
		Box(FString::Printf(TEXT("%s_%02d"), *Name, Index), Center, Size);
	}
}

AMeridianInteractableActor* FMeridianGrayboxBuilder::Interactable(const FString& Name, const FVector& Center, const FVector& Size,
	const FString& ActionText, const FString& TargetName, TArray<FMeridianGameplayAction> Actions)
{
	return InteractableOf<AMeridianInteractableActor>(Name, Center, Size, ActionText, TargetName, MoveTemp(Actions));
}

void FMeridianGrayboxBuilder::ConfigureInteractable(AMeridianInteractableActor* Actor, const FString& Name, const FString& ActionText,
	const FString& TargetName, TArray<FMeridianGameplayAction> Actions)
{
	Actor->Mesh->SetMobility(EComponentMobility::Movable);
	Actor->Prompt.ActionText = FText::FromString(ActionText);
	Actor->Prompt.TargetName = FText::FromString(TargetName);
	Actor->Actions = MoveTemp(Actions);
	Label(Actor, Name);
}

AMeridianSecurityDetector* FMeridianGrayboxBuilder::Detector(const FString& Name, const FVector& Location, float Yaw,
	const FMeridianDetectorParams& Params, const FVector& Recovery, float RecoveryYaw, TSubclassOf<AMeridianSecurityDetector> Class)
{
	AMeridianSecurityDetector* Actor = World->SpawnActor<AMeridianSecurityDetector>(Class ? Class.Get() : AMeridianSecurityDetector::StaticClass(),
		FTransform(FRotator(0.0f, Yaw, 0.0f), Location));
	Actor->Body->SetMobility(EComponentMobility::Movable);
	Actor->Params = Params;
	Actor->RecoveryLocation = Recovery;
	Actor->RecoveryYaw = RecoveryYaw;
	Label(Actor, Name);
	return Actor;
}

AMeridianWildlife* FMeridianGrayboxBuilder::Wildlife(const FString& Name, const FVector& Location, const FVector& Size, FName SpeciesId,
	const FString& SpeciesName, const FMeridianWildlifeParams& Params)
{
	AMeridianWildlife* Actor = World->SpawnActor<AMeridianWildlife>(AMeridianWildlife::StaticClass(), FTransform(FRotator::ZeroRotator, Location));
	Actor->Body->SetMobility(EComponentMobility::Movable);
	Actor->Body->SetRelativeScale3D(Size / 100.0f);
	Actor->SpeciesId = SpeciesId;
	Actor->SpeciesName = FText::FromString(SpeciesName);
	Actor->Params = Params;
	Actor->PatrolPoints = { Location };
	Label(Actor, Name);
	return Actor;
}

AMeridianWaterVolume* FMeridianGrayboxBuilder::Water(const FString& Name, const FVector& Center, const FVector& Extent, float SurfaceZ,
	const FVector& Recovery, FName UnderwaterAudioStateId)
{
	AMeridianWaterVolume* Actor = World->SpawnActor<AMeridianWaterVolume>(AMeridianWaterVolume::StaticClass(), FTransform(Center));
	if (UBoxComponent* Box = Cast<UBoxComponent>(Actor->GetCollisionComponent()))
	{
		Box->SetBoxExtent(Extent);
	}
	Actor->SurfaceZ = SurfaceZ;
	Actor->RecoveryLocation = Recovery;
	Actor->UnderwaterAudioStateId = UnderwaterAudioStateId;
	Label(Actor, Name);
	return Actor;
}

AMeridianSonarTarget* FMeridianGrayboxBuilder::Sonar(const FString& Name, const FVector& Center, const FVector& Size, uint8 Kind, const FString& Description,
	TArray<FMeridianGameplayAction> RevealActions)
{
	AMeridianSonarTarget* Actor = World->SpawnActor<AMeridianSonarTarget>(AMeridianSonarTarget::StaticClass(), FTransform(FRotator::ZeroRotator, Center, Size / 100.0f));
	Actor->Mesh->SetMobility(EComponentMobility::Movable);
	Actor->Kind = static_cast<EMeridianSonarKind>(Kind);
	Actor->Description = FText::FromString(Description);
	Actor->RevealActions = MoveTemp(RevealActions);
	Label(Actor, Name);
	return Actor;
}

AMeridianRoomStateActor* FMeridianGrayboxBuilder::RoomState(const FString& Name, const FVector& Center, const FVector& Size,
	TArray<FMeridianDialogueCondition> ChangedWhen, bool bRemovedByChange)
{
	AMeridianRoomStateActor* Actor = World->SpawnActor<AMeridianRoomStateActor>(AMeridianRoomStateActor::StaticClass(),
		FTransform(FRotator::ZeroRotator, Center, Size / 100.0f));
	Actor->Mesh->SetMobility(EComponentMobility::Movable);
	Actor->ChangedWhen = MoveTemp(ChangedWhen);
	Actor->bRemovedByChange = bRemovedByChange;
	Label(Actor, Name);
	return Actor;
}

AMeridianHazardVolume* FMeridianGrayboxBuilder::Hazard(const FString& Name, const FVector& Center, const FVector& Extent, const FString& Warning,
	const FVector& Recovery, float RecoveryYaw)
{
	AMeridianHazardVolume* Actor = World->SpawnActor<AMeridianHazardVolume>(AMeridianHazardVolume::StaticClass(), FTransform(Center));
	if (UBoxComponent* Box = Cast<UBoxComponent>(Actor->GetCollisionComponent()))
	{
		Box->SetBoxExtent(Extent);
	}
	Actor->Warning = FText::FromString(Warning);
	Actor->RecoveryLocation = Recovery;
	Actor->RecoveryYaw = RecoveryYaw;
	Label(Actor, Name);
	return Actor;
}

AMeridianObjectiveVolume* FMeridianGrayboxBuilder::Volume(const FString& Name, const FVector& Center, const FVector& Extent, TArray<FMeridianGameplayAction> Actions)
{
	AMeridianObjectiveVolume* Actor = World->SpawnActor<AMeridianObjectiveVolume>(AMeridianObjectiveVolume::StaticClass(), FTransform(Center));
	if (UBoxComponent* Box = Cast<UBoxComponent>(Actor->GetCollisionComponent()))
	{
		Box->SetBoxExtent(Extent);
	}
	Actor->Actions = MoveTemp(Actions);
	Label(Actor, Name);
	return Actor;
}

AMeridianDreamField* FMeridianGrayboxBuilder::DreamField(const FString& Name, FName FieldId, const FVector& Center, const FVector& Extent,
	bool bGravity, bool bTime)
{
	AMeridianDreamField* Actor = World->SpawnActor<AMeridianDreamField>(AMeridianDreamField::StaticClass(), FTransform(Center));
	Actor->Bounds->SetBoxExtent(Extent);
	Actor->FieldId = FieldId;
	Actor->Rules.bHoldsGravity = bGravity;
	Actor->Rules.bHoldsTime = bTime;
	Label(Actor, Name);
	return Actor;
}

AMeridianDreamMatter* FMeridianGrayboxBuilder::DreamMatter(const FString& Name, FName FieldId, const FString& DisplayName, const FMeridianDreamMatterRule& Rule)
{
	AMeridianDreamMatter* Actor = World->SpawnActor<AMeridianDreamMatter>(AMeridianDreamMatter::StaticClass(),
		FTransform(FRotator::ZeroRotator, Rule.DownLocation, Rule.Extent / 50.0f));
	Actor->FieldId = FieldId;
	Actor->DisplayName = FText::FromString(DisplayName);
	Actor->Rule = Rule;
	Label(Actor, Name);
	return Actor;
}

AMeridianArrivalPoint* FMeridianGrayboxBuilder::Arrival(const FVector& Location, float Yaw, FGameplayTag ArrivalId)
{
	AMeridianArrivalPoint* Actor = World->SpawnActor<AMeridianArrivalPoint>(AMeridianArrivalPoint::StaticClass(), FTransform(FRotator(0, Yaw, 0), Location));
	Actor->ArrivalId = ArrivalId;
	Label(Actor, ArrivalId.ToString().Replace(TEXT("."), TEXT("_")));
	return Actor;
}

bool FMeridianGrayboxBuilder::Save()
{
	UPackage* Package = World->GetPackage();
	FAssetRegistryModule::AssetCreated(World);
	Package->MarkPackageDirty();
	const FString Filename = FPackageName::LongPackageNameToFilename(PackageName, FPackageName::GetMapPackageExtension());
	FSavePackageArgs Args;
	Args.TopLevelFlags = RF_Standalone;
	Args.SaveFlags = SAVE_None;
	Args.Error = GWarn; // surface the reason if saving fails
	const FSavePackageResultStruct Result = UPackage::Save(Package, World, *Filename, Args);
	const bool bSaved = Result.Result == ESavePackageResult::Success;
	UE_LOG(LogMeridianGraybox, Display, TEXT("%s %s (result %d)"), bSaved ? TEXT("Saved map") : TEXT("FAILED to save map"), *Filename,
		static_cast<int32>(Result.Result));
	return bSaved;
}

namespace MeridianGraybox
{
	FMeridianGameplayAction StartQuest(UMeridianQuestDefinition* Quest, bool bRequired)
	{
		FMeridianGameplayAction Action;
		Action.Type = EMeridianActionType::StartQuest;
		Action.Quest = Quest;
		Action.bRequired = bRequired;
		return Action;
	}

	FMeridianGameplayAction Objective(UMeridianQuestDefinition* Quest, const TCHAR* ObjectiveId, bool bRequired)
	{
		FMeridianGameplayAction Action;
		Action.Type = EMeridianActionType::CompleteObjective;
		Action.Quest = Quest;
		Action.ObjectiveId = ObjectiveId;
		Action.bRequired = bRequired;
		return Action;
	}

	FMeridianGameplayAction Dialogue(UMeridianDialogueDefinition* Definition)
	{
		FMeridianGameplayAction Action;
		Action.Type = EMeridianActionType::StartDialogue;
		Action.Dialogue = Definition;
		return Action;
	}

	FMeridianGameplayAction Travel(FGameplayTag WorldId)
	{
		FMeridianGameplayAction Action;
		Action.Type = EMeridianActionType::Travel;
		Action.WorldId = WorldId;
		return Action;
	}

	FMeridianGameplayAction Message(const TCHAR* Text)
	{
		FMeridianGameplayAction Action;
		Action.Type = EMeridianActionType::ShowMessage;
		Action.Message = FText::FromString(Text);
		return Action;
	}

	FMeridianGameplayAction Save()
	{
		FMeridianGameplayAction Action;
		Action.Type = EMeridianActionType::SaveGame;
		Action.bRequired = false;
		return Action;
	}

	FMeridianGameplayAction RestoreCharges()
	{
		FMeridianGameplayAction Action;
		Action.Type = EMeridianActionType::RestoreAbilityCharges;
		return Action;
	}

	FMeridianDialogueCondition ObjectiveDone(UMeridianQuestDefinition* Quest, const TCHAR* ObjectiveId)
	{
		FMeridianDialogueCondition Condition;
		Condition.Type = EMeridianDialogueConditionType::ObjectiveCompleted;
		Condition.Key = Quest->QuestId;
		Condition.FlagValue = ObjectiveId;
		return Condition;
	}

	FMeridianDialogueCondition QuestDone(UMeridianQuestDefinition* Quest)
	{
		FMeridianDialogueCondition Condition;
		Condition.Type = EMeridianDialogueConditionType::QuestStateIs;
		Condition.Key = Quest->QuestId;
		Condition.QuestState = EMeridianQuestState::Completed;
		return Condition;
	}

	FMeridianDialogueCondition HasEvidence(FName EvidenceId)
	{
		FMeridianDialogueCondition Condition;
		Condition.Type = EMeridianDialogueConditionType::HasEvidence;
		Condition.Key = EvidenceId;
		return Condition;
	}

	FMeridianGameplayAction InstallCarriage(const TCHAR* CarriageId)
	{
		FMeridianGameplayAction Action;
		Action.Type = EMeridianActionType::TrainInstallCarriage;
		Action.TrainId = CarriageId;
		return Action;
	}

	FMeridianGameplayAction SetPassenger(const TCHAR* PassengerId, const TCHAR* State)
	{
		FMeridianGameplayAction Action;
		Action.Type = EMeridianActionType::TrainSetPassenger;
		Action.TrainId = PassengerId;
		Action.TrainValue = State;
		return Action;
	}

	FMeridianGameplayAction MovePlayer(const FVector& Location, float Yaw)
	{
		FMeridianGameplayAction Action;
		Action.Type = EMeridianActionType::MovePlayer;
		Action.TargetLocation = Location;
		Action.TargetYaw = Yaw;
		return Action;
	}

	FMeridianGameplayAction GrantEvidence(const TCHAR* EvidenceId)
	{
		FMeridianGameplayAction Action;
		Action.Type = EMeridianActionType::GrantEvidence;
		Action.EvidenceId = EvidenceId;
		return Action;
	}

	FMeridianGameplayAction UnlockAbility(FGameplayTag AbilityId)
	{
		FMeridianGameplayAction Action;
		Action.Type = EMeridianActionType::UnlockAbility;
		Action.AbilityId = AbilityId;
		return Action;
	}

	FMeridianDialogueCondition WorldStateIs(const TCHAR* Key, const TCHAR* Value, bool bNegate)
	{
		FMeridianDialogueCondition Condition;
		Condition.Type = EMeridianDialogueConditionType::WorldStateEnumIs;
		Condition.Key = Key;
		Condition.FlagValue = Value;
		Condition.bNegate = bNegate;
		return Condition;
	}

	FMeridianGameplayAction ShowEpilogue()
	{
		FMeridianGameplayAction Action;
		Action.Type = EMeridianActionType::ShowEpilogue;
		return Action;
	}

	FMeridianDialogueCondition QuestActive(UMeridianQuestDefinition* Quest)
	{
		FMeridianDialogueCondition Condition;
		Condition.Type = EMeridianDialogueConditionType::QuestStateIs;
		Condition.Key = Quest ? Quest->QuestId : NAME_None;
		Condition.QuestState = EMeridianQuestState::Active;
		return Condition;
	}

	FMeridianGameplayAction DistractDetector(const TCHAR* Tag, const FVector& Point, float Seconds, const TCHAR* SoundPath)
	{
		FMeridianGameplayAction Action;
		Action.Type = EMeridianActionType::DistractDetector;
		Action.TargetTag = Tag;
		Action.TargetLocation = Point;
		Action.DurationSeconds = Seconds;
		if (SoundPath)
		{
			Action.Sound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(SoundPath));
		}
		return Action;
	}

	FMeridianGameplayAction BoardVehicle(const TCHAR* Tag)
	{
		FMeridianGameplayAction Action;
		Action.Type = EMeridianActionType::BoardVehicle;
		Action.TargetTag = Tag;
		return Action;
	}

	FMeridianGameplayAction OpenFieldBook(const TCHAR* Page)
	{
		FMeridianGameplayAction Action;
		Action.Type = EMeridianActionType::OpenFieldBook;
		Action.TargetTag = Page;
		return Action;
	}

	FMeridianDialogueCondition WorldStateAtLeast(const TCHAR* Key, int32 Value, bool bNegate)
	{
		FMeridianDialogueCondition Condition;
		Condition.Type = EMeridianDialogueConditionType::WorldStateIntAtLeast;
		Condition.Key = Key;
		Condition.IntValue = Value;
		Condition.bNegate = bNegate;
		return Condition;
	}

	FMeridianDialogueCondition ChoiceIs(const TCHAR* Key, const TCHAR* Value)
	{
		FMeridianDialogueCondition Condition;
		Condition.Type = EMeridianDialogueConditionType::ChoiceFlagEquals;
		Condition.Key = Key;
		Condition.FlagValue = Value;
		return Condition;
	}

	FMeridianDialogueCondition WorldStateTrue(const TCHAR* Key)
	{
		FMeridianDialogueCondition Condition;
		Condition.Type = EMeridianDialogueConditionType::WorldStateBoolIs;
		Condition.Key = Key;
		Condition.bBoolValue = true;
		return Condition;
	}
}
