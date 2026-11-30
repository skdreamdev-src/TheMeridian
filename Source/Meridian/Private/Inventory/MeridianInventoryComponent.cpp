#include "Inventory/MeridianInventoryComponent.h"
#include "Core/MeridianProfileAccess.h"
#include "Inventory/MeridianInventoryTypes.h"
#include "Inventory/MeridianItemDefinition.h"
#include "Save/MeridianSaveTypes.h"

namespace
{
	FMeridianResult ReportInventory(const TCHAR* Operation, const FMeridianResult& Result)
	{
		return MeridianProfile::LogIfFailed(TEXT("Inventory"), Operation, Result);
	}
}

UMeridianInventoryComponent::UMeridianInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

FMeridianResult UMeridianInventoryComponent::AddItem(UMeridianItemDefinition* Item, int32 Quantity)
{
	FMeridianSaveData* Profile = MeridianProfile::GetActive(this);
	if (!Profile)
	{
		return ReportInventory(TEXT("AddItem"), FMeridianResult::Fail(EMeridianReason::NoActiveProfile));
	}
	if (!Item)
	{
		return ReportInventory(TEXT("AddItem"), FMeridianResult::Fail(EMeridianReason::InvalidArgument, TEXT("null item")));
	}

	TArray<FMeridianItemStack>& Carried = Profile->Player.Inventory.Carried;
	const FMeridianResult Result = MeridianInventory::Add(Carried, Item->ItemId, Quantity, Item->MaxStack);
	if (Result.IsOk())
	{
		OnInventoryChanged.Broadcast(Item->ItemId, MeridianInventory::GetQuantity(Carried, Item->ItemId));
	}
	return ReportInventory(TEXT("AddItem"), Result);
}

FMeridianResult UMeridianInventoryComponent::RemoveItem(UMeridianItemDefinition* Item, int32 Quantity)
{
	FMeridianSaveData* Profile = MeridianProfile::GetActive(this);
	if (!Profile)
	{
		return ReportInventory(TEXT("RemoveItem"), FMeridianResult::Fail(EMeridianReason::NoActiveProfile));
	}
	if (!Item)
	{
		return ReportInventory(TEXT("RemoveItem"), FMeridianResult::Fail(EMeridianReason::InvalidArgument, TEXT("null item")));
	}

	TArray<FMeridianItemStack>& Carried = Profile->Player.Inventory.Carried;
	const FMeridianResult Result = MeridianInventory::Remove(Carried, Item->ItemId, Quantity);
	if (Result.IsOk())
	{
		OnInventoryChanged.Broadcast(Item->ItemId, MeridianInventory::GetQuantity(Carried, Item->ItemId));
	}
	return ReportInventory(TEXT("RemoveItem"), Result);
}

FMeridianResult UMeridianInventoryComponent::MoveToMeridianStorage(UMeridianItemDefinition* Item, int32 Quantity)
{
	FMeridianSaveData* Profile = MeridianProfile::GetActive(this);
	if (!Profile)
	{
		return ReportInventory(TEXT("MoveToMeridianStorage"), FMeridianResult::Fail(EMeridianReason::NoActiveProfile));
	}
	if (!Item)
	{
		return ReportInventory(TEXT("MoveToMeridianStorage"), FMeridianResult::Fail(EMeridianReason::InvalidArgument, TEXT("null item")));
	}

	FMeridianInventoryData& Inventory = Profile->Player.Inventory;
	const FMeridianResult Result = MeridianInventory::Transfer(Inventory.Carried, Inventory.Stored, Item->ItemId, Quantity, /*ToMaxStack*/ 0);
	if (Result.IsOk())
	{
		OnInventoryChanged.Broadcast(Item->ItemId, MeridianInventory::GetQuantity(Inventory.Carried, Item->ItemId));
	}
	return ReportInventory(TEXT("MoveToMeridianStorage"), Result);
}

FMeridianResult UMeridianInventoryComponent::TakeFromMeridianStorage(UMeridianItemDefinition* Item, int32 Quantity)
{
	FMeridianSaveData* Profile = MeridianProfile::GetActive(this);
	if (!Profile)
	{
		return ReportInventory(TEXT("TakeFromMeridianStorage"), FMeridianResult::Fail(EMeridianReason::NoActiveProfile));
	}
	if (!Item)
	{
		return ReportInventory(TEXT("TakeFromMeridianStorage"), FMeridianResult::Fail(EMeridianReason::InvalidArgument, TEXT("null item")));
	}

	FMeridianInventoryData& Inventory = Profile->Player.Inventory;
	const FMeridianResult Result = MeridianInventory::Transfer(Inventory.Stored, Inventory.Carried, Item->ItemId, Quantity, Item->MaxStack);
	if (Result.IsOk())
	{
		OnInventoryChanged.Broadcast(Item->ItemId, MeridianInventory::GetQuantity(Inventory.Carried, Item->ItemId));
	}
	return ReportInventory(TEXT("TakeFromMeridianStorage"), Result);
}

int32 UMeridianInventoryComponent::GetCarriedQuantity(FName ItemId) const
{
	const FMeridianSaveData* Profile = MeridianProfile::GetActive(this);
	return Profile ? MeridianInventory::GetQuantity(Profile->Player.Inventory.Carried, ItemId) : 0;
}

int32 UMeridianInventoryComponent::GetStoredQuantity(FName ItemId) const
{
	const FMeridianSaveData* Profile = MeridianProfile::GetActive(this);
	return Profile ? MeridianInventory::GetQuantity(Profile->Player.Inventory.Stored, ItemId) : 0;
}
