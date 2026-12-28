// Copyright FaceSoftware. All Rights Reserved.


#include "Components/ReplicatedInventoryData.h"

#include "Async/Async.h"
#include "Components/LimenInventoryComponent.h"
#include "Components/LimenSlotInventoryComponent.h"
#include "LogMacros/LimenInteractionLogMacros.h"
#include "LogMacros/LimenLogMacros.h"


FLimenReplicatedInventoryItem::FLimenReplicatedInventoryItem(AActor* InItem)
{
	check(InItem != nullptr);

	ItemClass = InItem->GetClass();
	ItemInstance = InItem;
}

FLimenReplicatedInventoryItem::FLimenReplicatedInventoryItem()
{
}

void FLimenReplicatedInventoryItem::PreReplicatedRemove(const FLimenReplicatedInventoryArray& InArraySerializer)
{
	if (InArraySerializer.OwnerInventory.IsValid() && InArraySerializer.OwnerInventory->GetOwner() &&
		!InArraySerializer.OwnerInventory->GetOwner()->HasAuthority() && AppliedItem)
	{
		InArraySerializer.OwnerInventory->GetItem(AppliedItem.Get());
	}
	AppliedItem = nullptr;
}

void FLimenReplicatedInventoryItem::PostReplicatedAdd(const FLimenReplicatedInventoryArray& InArraySerializer)
{
	ULimenInventoryComponent* Inventory = InArraySerializer.OwnerInventory.Get();
	if (!Inventory || !Inventory->GetOwner() || Inventory->GetOwner()->HasAuthority() || !ItemInstance.IsValid()) { return; }
	if (AppliedItem == ItemInstance.Get()) { return; }
	PreReplicatedRemove(InArraySerializer);
	const TScriptInterface<ILimenInventoryItem> Item(ItemInstance.Get());
	if (!Item) { return; }
	AppliedItem = ItemInstance.Get();
	if (!Inventory->ContainsItem(Item))
	{
		Inventory->AddItemToRegistry(Item);
		Inventory->ItemAddedInternal(Item);
	}
}

void FLimenReplicatedInventoryItem::PostReplicatedChange(const FLimenReplicatedInventoryArray& InArraySerializer)
{
	PostReplicatedAdd(InArraySerializer);
}


FString FLimenReplicatedInventoryItem::GetDebugString()
{
	return ItemInstance.IsValid() ? ItemInstance->GetName() : TEXT("Invalid Item");
}

void FLimenReplicatedInventoryArray::PreReplicatedRemove(const TArrayView<int32>& RemovedIndices, int32 FinalSize)
{
}

void FLimenReplicatedInventoryArray::PostReplicatedAdd(const TArrayView<int32>& AddedIndices, int32 FinalSize)
{
}

void FLimenReplicatedInventoryArray::PostReplicatedChange(const TArrayView<int32>& ChangedIndices, int32 FinalSize)
{
}

void FLimenReplicatedInventoryArray::PostReplicatedReceive(const FFastArraySerializer::FPostReplicatedReceiveParameters& Parameters)
{
	for (FLimenReplicatedInventoryItem& Item : Items) { Item.PostReplicatedAdd(*this); }
}

///
///
///

FLimenReplicatedInventorySlot::FLimenReplicatedInventorySlot()
{
}

FLimenReplicatedInventorySlot::FLimenReplicatedInventorySlot(const FName& InSlotName) : SlotName(InSlotName)
{
}

void FLimenReplicatedInventorySlot::PreReplicatedRemove(const FLimenReplicatedInventorySlotsArray& InArraySerializer)
{
}

void FLimenReplicatedInventorySlot::PostReplicatedAdd(const FLimenReplicatedInventorySlotsArray& InArraySerializer)
{
}

void FLimenReplicatedInventorySlot::PostReplicatedChange(const FLimenReplicatedInventorySlotsArray& InArraySerializer)
{
}

FString FLimenReplicatedInventorySlot::GetDebugString()
{
	return TEXT("FLimenReplicatedInventorySlot");
}

bool FLimenReplicatedInventorySlot::operator==(const FName& InSlotName) const
{
	return SlotName == InSlotName;
}

bool FLimenReplicatedInventorySlot::operator==(const FLimenReplicatedInventorySlot& Other) const
{
	return SlotName == Other.SlotName;
}

bool FLimenReplicatedInventorySlot::operator==(const TScriptInterface<ILimenSlotInventoryItem>& InItem) const
{
	return Item == InItem;
}

void FLimenReplicatedInventorySlotsArray::PreReplicatedRemove(const TArrayView<int32>& RemovedIndices, int32 FinalSize)
{
	if (!Owner.IsValid()) { return; }
	for (const int32 Idx : RemovedIndices)
	{
		const FName SlotName = Items[Idx].SlotName;
		Owner->SlotRemoved(SlotName);
	}
}

void FLimenReplicatedInventorySlotsArray::PostReplicatedAdd(const TArrayView<int32>& AddedIndices, int32 FinalSize)
{
	if (!Owner.IsValid()) { return; }
	for (const int32 Idx : AddedIndices)
	{
		const FName SlotName = Items[Idx].SlotName;
		Owner->SlotAdded(SlotName);
		Owner->SlotItemUpdated(SlotName, Items[Idx].Item);
	}
}

void FLimenReplicatedInventorySlotsArray::PostReplicatedChange(const TArrayView<int32>& ChangedIndices, int32 FinalSize)
{
	if (!Owner.IsValid()) { return; }
	for (const int32 Idx : ChangedIndices)
	{
		const FName SlotName = Items[Idx].SlotName;
		const TScriptInterface<ILimenSlotInventoryItem> Item = Items[Idx].Item;
		Owner->SlotItemUpdated(SlotName, Item);
	}
}

void FLimenReplicatedInventorySlotsArray::PostReplicatedReceive(const FFastArraySerializer::FPostReplicatedReceiveParameters& Parameters)
{
	if (!Owner.IsValid()) { return; }
	for (const FLimenReplicatedInventorySlot& Slot : Items)
	{
		Owner->SlotAdded(Slot.SlotName);
		Owner->SlotItemUpdated(Slot.SlotName, Slot.Item);
	}
}
