// Copyright FaceSoftware. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Net/Serialization/FastArraySerializer.h"
#include "Network/LimenNetworkUtils.h"
#include "ReplicatedInventoryData.generated.h"


class ILimenInventory;
struct FLimenReplicatedInventorySlotsArray;
class ILimenSlotInventoryItem;
class ULimenSlotInventoryComponent;
struct FLimenReplicatedInventoryArray;
class ALimenItemBase;
class ULimenInventoryComponent;


///
/// ULimenInventoryComponent
///

USTRUCT()
/** Fast-array entry representing one replicated inventory item. */
struct FLimenReplicatedInventoryItem : public FFastArraySerializerItem
{
	GENERATED_BODY()

	/** Class of the item represented by this replicated entry. */
	UPROPERTY()
	TSoftClassPtr<AActor> ItemClass;
	/** Runtime actor instance associated with the entry, when available. */
	UPROPERTY()
	TWeakObjectPtr<AActor> ItemInstance;
	/** Locally applied actor instance; transient and not sent over the network. */
	UPROPERTY(NotReplicated, Transient)
	TObjectPtr<AActor> AppliedItem;

	/** Creates an inventory entry for an item actor. */
	explicit FLimenReplicatedInventoryItem(AActor* InItem);
	/** Creates an empty replicated inventory entry. */
	FLimenReplicatedInventoryItem();

	/**
	 * Called right before deleting an element during replication.
	 * 
	 * @param InArraySerializer	Array serializer that owns the item and has triggered the replication call
	 * 
	 * NOTE: intentionally not virtual; invoked via templated code, @see FExampleItemEntry
	 */
	void PreReplicatedRemove(const FLimenReplicatedInventoryArray& InArraySerializer);
	/**
	 * Called after adding and serializing a new element
	 *
	 * @param InArraySerializer	Array serializer that owns the item and has triggered the replication call
	 * 
	 * NOTE: intentionally not virtual; invoked via templated code, @see FExampleItemEntry
	 */
	void PostReplicatedAdd(const FLimenReplicatedInventoryArray& InArraySerializer);
	/**
	 * Called after updating an existing element with new data
	 *
	 * @param InArraySerializer	Array serializer that owns the item and has triggered the replication call
	 * NOTE: intentionally not virtual; invoked via templated code, @see FExampleItemEntry
	 */
	 void PostReplicatedChange(const FLimenReplicatedInventoryArray& InArraySerializer);

	/**
	 * Called when logging LogNetFastTArray (log or lower verbosity)
	 *
	 * NOTE: intentionally not virtual; invoked via templated code.
	 * @see FExampleItemEntry
	 */
	FString GetDebugString();
};


USTRUCT()
/** Fast-array serializer and owner context for replicated inventory items. */
struct FLimenReplicatedInventoryArray : public FFastArraySerializer
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<FLimenReplicatedInventoryItem> Items;
	UPROPERTY()
	TWeakObjectPtr<ULimenInventoryComponent> OwnerInventory;

	/** Serializes only changes to the fast array. */
	bool NetDeltaSerialize(FNetDeltaSerializeInfo & DeltaParms)
	{
		return FastArrayDeltaSerialize<FLimenReplicatedInventoryItem, FLimenReplicatedInventoryArray>(
			Items, DeltaParms, *this);
	}

	/**
	 * Called before removing elements and after the elements themselves are notified.  The indices are valid for this function call only!
	 *
	 * NOTE: intentionally not virtual; invoked via templated code, @see FExampleItemEntry
	 */
	void PreReplicatedRemove(const TArrayView<int32>& RemovedIndices, int32 FinalSize);

	/**
	 * Called after adding all new elements and after the elements themselves are notified.  The indices are valid for this function call only!
	 *
	 * NOTE: intentionally not virtual; invoked via templated code, @see FExampleItemEntry
	 */
	void PostReplicatedAdd(const TArrayView<int32>& AddedIndices, int32 FinalSize);

	/**
	 * Called after updating all existing elements with new data and after the elements themselves are notified. The indices are valid for this function call only!
	 *
	 * NOTE: intentionally not virtual; invoked via templated code, @see FExampleItemEntry
	 */
	void PostReplicatedChange(const TArrayView<int32>& ChangedIndices, int32 FinalSize);
	/** Completes inventory synchronization after a replicated receive pass. */
	void PostReplicatedReceive(const FFastArraySerializer::FPostReplicatedReceiveParameters& Parameters);
};

DECLARE_STRUCT_OPS_TYPE_TRAITS(FLimenReplicatedInventoryArray)



///
/// ULimenSlotInventoryComponent
///

USTRUCT()
/** Fast-array entry representing a named slot and its assigned item. */
struct FLimenReplicatedInventorySlot : public FFastArraySerializerItem
{
	GENERATED_BODY()

	/** Name identifying the inventory slot. */
	UPROPERTY()
	FName SlotName;
	/** Item currently assigned to the slot. */
	UPROPERTY()
	TScriptInterface<ILimenSlotInventoryItem> Item;

	/** Creates an empty slot entry. */
	FLimenReplicatedInventorySlot();
	/** Creates a slot entry with the specified slot name. */
	explicit FLimenReplicatedInventorySlot(const FName& InSlotName);

	/**
	 * Called right before deleting element during replication.
	 * 
	 * @param InArraySerializer	Array serializer that owns the item and has triggered the replication call
	 * 
	 * NOTE: intentionally not virtual; invoked via templated code, @see FExampleItemEntry
	 */
	void PreReplicatedRemove(const FLimenReplicatedInventorySlotsArray& InArraySerializer);
	/**
	 * Called after adding and serializing a new element
	 *
	 * @param InArraySerializer	Array serializer that owns the item and has triggered the replication call
	 * 
	 * NOTE: intentionally not virtual; invoked via templated code, @see FExampleItemEntry
	 */
	void PostReplicatedAdd(const FLimenReplicatedInventorySlotsArray& InArraySerializer);
	/**
	 * Called after updating an existing element with new data
	 *
	 * @param InArraySerializer	Array serializer that owns the item and has triggered the replication call
	 * NOTE: intentionally not virtual; invoked via templated code, @see FExampleItemEntry
	 */
	 void PostReplicatedChange(const FLimenReplicatedInventorySlotsArray& InArraySerializer);

	/**
	 * Called when logging LogNetFastTArray (log or lower verbosity)
	 *
	 * NOTE: intentionally not virtual; invoked via templated code.
	 * @see FExampleItemEntry
	 */
	FString GetDebugString();
	
	/** Compares this entry's slot name with a name. */
	bool operator==(const FName& InSlotName) const;
	/** Compares two entries by their slot names. */
	bool operator==(const FLimenReplicatedInventorySlot& Other) const;
	/** Tests whether the specified item is assigned to this slot. */
	bool operator==(const TScriptInterface<ILimenSlotInventoryItem>& InItem) const;
};
/** Hashes a replicated slot by its name. */
FORCEINLINE uint32 GetTypeHash(const FLimenReplicatedInventorySlot& Slot)
{
	return GetTypeHash(Slot.SlotName);
}


USTRUCT()
/** Fast-array serializer and owner context for replicated inventory slots. */
struct FLimenReplicatedInventorySlotsArray : public FFastArraySerializer
{
	GENERATED_BODY()

	/** Replicated slot entries. */
	UPROPERTY()
	TArray<FLimenReplicatedInventorySlot> Items;
	/** Inventory component that owns this replicated array. */
	UPROPERTY()
	TWeakObjectPtr<ULimenSlotInventoryComponent> Owner;

	/** Serializes only changes to the fast array. */
	bool NetDeltaSerialize(FNetDeltaSerializeInfo & DeltaParms)
	{
		return FastArrayDeltaSerialize<FLimenReplicatedInventorySlot, FLimenReplicatedInventorySlotsArray>(
			Items, DeltaParms, *this);
	}

	/**
	 * Called before removing elements and after the elements themselves are notified.  The indices are valid for this function call only!
	 *
	 * NOTE: intentionally not virtual; invoked via templated code, @see FExampleItemEntry
	 */
	void PreReplicatedRemove(const TArrayView<int32>& RemovedIndices, int32 FinalSize);

	/**
	 * Called after adding all new elements and after the elements themselves are notified.  The indices are valid for this function call only!
	 *
	 * NOTE: intentionally not virtual; invoked via templated code, @see FExampleItemEntry
	 */
	void PostReplicatedAdd(const TArrayView<int32>& AddedIndices, int32 FinalSize);

	/**
	 * Called after updating all existing elements with new data and after the elements themselves are notified. The indices are valid for this function call only!
	 *
	 * NOTE: intentionally not virtual; invoked via templated code, @see FExampleItemEntry
	 */
	void PostReplicatedChange(const TArrayView<int32>& ChangedIndices, int32 FinalSize);
	/** Completes slot synchronization after a replicated receive pass. */
	void PostReplicatedReceive(const FFastArraySerializer::FPostReplicatedReceiveParameters& Parameters);
};

DECLARE_STRUCT_OPS_TYPE_TRAITS(FLimenReplicatedInventorySlotsArray)

