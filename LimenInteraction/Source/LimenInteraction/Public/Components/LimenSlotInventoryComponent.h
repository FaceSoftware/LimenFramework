// Copyright FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "ReplicatedInventoryData.h"
#include "Components/ActorComponent.h"
#include "Interfaces/LimenInventory.h"
#include "LimenSlotInventoryComponent.generated.h"


class ALimenItemBase;
class ILimenSlotInventoryItem;

/** Slot identifier and item-class restrictions for a slot inventory. */
USTRUCT(BlueprintType)
struct FLimenInventorySlot
{
	GENERATED_BODY()
	
	/** Creates an unnamed inventory slot. */
	FLimenInventorySlot() = default;
	/** Creates a slot with the supplied identifier. */
	explicit FLimenInventorySlot(const FName& InSlotName)
	{
		SlotName = InSlotName;
	}
	
	/** Stable name used to find this slot. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FName SlotName;
	/** Item classes permitted in this slot. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TArray<TObjectPtr<UClass>> AllowedClasses;

	/** Compares slots by their name. */
	bool operator==(const FLimenInventorySlot& Other) const
	{
		return SlotName == Other.SlotName;
	}	
	/** Tests whether this slot has the supplied name. */
	bool operator==(const FName& InSlotName) const
	{
		return SlotName == InSlotName;
	}
};
/** Hashes a configured slot by its stable name. */
FORCEINLINE uint32 GetTypeHash(const FLimenInventorySlot& Slot)
{
	return GetTypeHash(Slot.SlotName);
}


/** Inventory component that assigns compatible items to named slots. */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LIMENINTERACTION_API ULimenSlotInventoryComponent : public UActorComponent /*, public ILimenInventory */
{
	GENERATED_BODY()
	
	friend FLimenReplicatedInventorySlotsArray;

public:
	DECLARE_MULTICAST_DELEGATE_TwoParams(FSlotUpdate, const FName& /* SlotName */, const TScriptInterface<ILimenSlotInventoryItem>& /* Item */)
	/** Broadcast when the item assigned to a slot changes. */
	FSlotUpdate OnSlotItemUpdated;
	/** Broadcast when a slot is created. */
	FSlotUpdate OnSlotCreated;
	/** Broadcast when a slot is removed. */
	FSlotUpdate OnSlotRemoved;
	
	/** Creates the component and its slot replication state. */
	ULimenSlotInventoryComponent();
	/** Creates configured slots and initializes replication ownership. */
	virtual void InitializeComponent() override;
	/** Registers slot data for replication. */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	
	// virtual FInventoryUpdate& GetOnInventoryUpdated() override;
	// virtual FInventoryUpdate& GetOnInventoryRefreshed() override;
	// virtual FInventoryItemUpdate& GetOnItemFailedToAdd() override;
	// virtual FInventoryItemUpdate& GetOnItemAdded() override;
	// virtual FInventoryItemUpdate& GetOnItemRemoved() override;
	// virtual FInventoryItemUpdate& GetOnItemUpdated() override;
	
	/** Returns the named slot, creating it when it does not exist. */
	FLimenInventorySlot& FindOrAddSlot(const FName& SlotName);
	/** Removes the named slot and its assigned item, if present. */
	void RemoveSlot(const FName& SlotName);
	
	/** Creates a slot at runtime using the supplied name. */
	void DynamicAddSlot(const FName SlotName);
	/** Removes a slot created or configured at runtime. */
	void DynamicRemoveSlot(const FName SlotName);
	
	/** Returns whether a slot with the supplied name exists. */
	bool DoesSlotExist(const FName& SlotName) const;

	/** Assigns an item to a compatible named slot. */
	bool AddItem(const FName& SlotName, const TScriptInterface<ILimenSlotInventoryItem>& Item);
	/** Removes the specified item from whichever slot currently contains it. */
	bool GetItem(const TScriptInterface<ILimenSlotInventoryItem>& Item);
	/** Removes and returns the item assigned to the named slot. */
	TScriptInterface<ILimenSlotInventoryItem> GetItemFromSlot(const FName& SlotName);
	/** Returns the item in a slot cast to the requested UObject type, or null on mismatch. */
	template<typename T>
	T* GetItemFromSlot(const FName& SlotName)
	{
		static_assert(TIsDerivedFrom<T, UObject>::Value);		
		return Cast<T>(GetItemFromSlot(SlotName).GetObject());
	}
	/** Returns the item in a slot as the requested interface. */
	template<typename T>
	TScriptInterface<T> GetItemInterfaceFromSlot(const FName& SlotName)
	{
		static_assert(TIsIInterface<T>::Value);		
		return TScriptInterface<T>(GetItemFromSlot(SlotName).GetObject());
	}

	/** Returns the item in a slot without removing it. */
	TScriptInterface<ILimenSlotInventoryItem> PeekItemFromSlot(FName SlotName) const;
	/** Returns the item in a slot as the requested UObject type without removing it. */
	template<typename T>
	T* PeekItemFromSlot(const FName& SlotName)
	{
		static_assert(TIsDerivedFrom<T, UObject>::Value);		
		return Cast<T>(PeekItemFromSlot(SlotName).GetObject());
	}
	/** Returns the item in a slot as the requested interface without removing it. */
	template<typename T>
	TScriptInterface<T> PeekItemInterfaceFromSlot(const FName& SlotName)
	{
		static_assert(TIsIInterface<T>::Value);		
		return TScriptInterface<T>(PeekItemFromSlot(SlotName).GetObject());
	}

protected:
	/** Configured and dynamically created slots owned by this inventory. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TSet<FLimenInventorySlot> Slots;

private:
	/** Replicated slot entries received by this component. */
	UPROPERTY(Replicated)
	FLimenReplicatedInventorySlotsArray ReplicatedSlots;
	/** Local set used to reconcile replicated slot entries. */
	TSet<FLimenReplicatedInventorySlot> ReplicatedSlotsSet;
	
	/** Creates runtime slot state from the configured slot definitions. */
	void CreateSlots();
	
	/** Broadcasts and replicates the creation of a slot. */
	void SlotAdded(const FName& SlotName);
	/** Broadcasts and replicates the removal of a slot. */
	void SlotRemoved(const FName& SlotName);
	/** Broadcasts and replicates an update to a slot's assigned item. */
	void SlotItemUpdated(const FName& SlotName, const TScriptInterface<ILimenSlotInventoryItem>& Item);
};
