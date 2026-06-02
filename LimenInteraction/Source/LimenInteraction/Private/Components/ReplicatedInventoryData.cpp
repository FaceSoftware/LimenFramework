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
	AsyncTask(ENamedThreads::GameThread, [this, InArraySerializer]
	{
		if (!InArraySerializer.OwnerInventory.IsValid() || !InArraySerializer.OwnerInventory->GetOwner())
		{
			return;
		}

		check(!InArraySerializer.OwnerInventory->GetOwner()->HasAuthority())
		check(ItemInstance.IsValid())
		
		const bool bWasNotPredicted = InArraySerializer.OwnerInventory->GetItem(ItemInstance.Get());
		if (bWasNotPredicted)
		{
			STATIC_LIMEN_LOG(LogLimenInteraction, Warning, FString(TEXT("FLimenReplicatedInventoryItemRegistry")),
				TEXT("Missed item removal prediction. Item: %s"), *ItemInstance->GetName());
		}
	});
}

void FLimenReplicatedInventoryItem::PostReplicatedAdd(const FLimenReplicatedInventoryArray& InArraySerializer)
{
	AsyncTask(ENamedThreads::GameThread, [this, InArraySerializer]
	{
		if (!InArraySerializer.OwnerInventory.IsValid() || !InArraySerializer.OwnerInventory->GetOwner())
		{
			return;
		}
		
		check(!InArraySerializer.OwnerInventory->GetOwner()->HasAuthority())
		check(ItemInstance.IsValid())
		
		const bool bWasNotPredicted = InArraySerializer.OwnerInventory->AddItem(ItemInstance.Get());
		if (bWasNotPredicted)
		{
			STATIC_LIMEN_LOG(LogLimenInteraction, Warning, FString(TEXT("FLimenReplicatedInventoryItemRegistry")),
				TEXT("Missed item addition prediction. Item: %s"), *ItemInstance->GetName());
		}
	});
}

void FLimenReplicatedInventoryItem::PostReplicatedChange(const FLimenReplicatedInventoryArray& InArraySerializer)
{
	checkNoEntry()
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
	for (const int32 Idx : RemovedIndices)
	{
		const FName SlotName = Items[Idx].SlotName;
		const TWeakObjectPtr OwnerCopy = Owner;
		AsyncTask(ENamedThreads::GameThread, [OwnerCopy, SlotName]
		{
			if (!OwnerCopy.IsValid()) { return; }
			OwnerCopy->SlotRemoved(SlotName);
		});
	}
}

void FLimenReplicatedInventorySlotsArray::PostReplicatedAdd(const TArrayView<int32>& AddedIndices, int32 FinalSize)
{
	for (const int32 Idx : AddedIndices)
	{
		const FName SlotName = Items[Idx].SlotName;
		const TWeakObjectPtr OwnerCopy = Owner;
		AsyncTask(ENamedThreads::GameThread, [OwnerCopy, SlotName]
		{
			if (!OwnerCopy.IsValid()) { return; }
			OwnerCopy->SlotAdded(SlotName);
		});	
	}
}

void FLimenReplicatedInventorySlotsArray::PostReplicatedChange(const TArrayView<int32>& ChangedIndices, int32 FinalSize)
{
	for (const int32 Idx : ChangedIndices)
	{
		const FName SlotName = Items[Idx].SlotName;
		const TScriptInterface<ILimenSlotInventoryItem> Item = Items[Idx].Item;
		const TWeakObjectPtr OwnerCopy = Owner;
		AsyncTask(ENamedThreads::GameThread, [OwnerCopy, SlotName, Item]
		{
			if (!OwnerCopy.IsValid()) { return; }
			OwnerCopy->SlotItemUpdated(SlotName, Item);
		});	
	}
}
