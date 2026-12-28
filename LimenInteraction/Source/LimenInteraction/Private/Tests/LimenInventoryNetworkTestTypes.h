// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/LimenInventoryComponent.h"
#include "Components/LimenSlotInventoryComponent.h"
#include "Interfaces/LimenSlotInventoryItem.h"
#include "Items/LimenItemBase.h"
#include "LimenInventoryNetworkTestTypes.generated.h"

/** Replicated item actor used by inventory transport tests. */
UCLASS(NotBlueprintable, Transient)
class ALimenNetworkTestItem : public ALimenItemBase
{
	GENERATED_BODY()

public:
	/** Enables replication and relevance for network test clients. */
	ALimenNetworkTestItem();
};

/** Derived test item for verifying inventory class filtering. */
UCLASS(NotBlueprintable, Transient)
class ALimenNetworkTestDerivedItem : public ALimenNetworkTestItem
{
	GENERATED_BODY()
};

/** Test item compatible with the configured inventory slots. */
UCLASS(NotBlueprintable, Transient)
class ALimenNetworkTestSlotItem : public ALimenNetworkTestItem, public ILimenSlotInventoryItem
{
	GENERATED_BODY()

public:
	/** Returns the slot names accepted by this test item. */
	virtual TArray<FName> CompatibleSlots() const override { return {TEXT("Left"), TEXT("Right")}; }
	/** Returns the test item's preferred slot. */
	virtual FName DefaultSlot() const override { return TEXT("Left"); }
};

/** Derived slot item used to test restricted slot class acceptance. */
UCLASS(NotBlueprintable, Transient)
class ALimenNetworkTestDerivedSlotItem : public ALimenNetworkTestSlotItem
{
	GENERATED_BODY()
};

/** Replicated actor hosting source, destination, and slot inventories. */
UCLASS(NotBlueprintable, Transient)
class ALimenNetworkTestInventory : public AActor
{
	GENERATED_BODY()

public:
	/** Creates the replicated inventories and their test slot definitions. */
	ALimenNetworkTestInventory();
	/** Registers replicated item references and the transport stage. */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Source inventory exercised by tests. */
	UPROPERTY()
	TObjectPtr<ULimenInventoryComponent> Source;
	/** Destination inventory used for item transfers. */
	UPROPERTY()
	TObjectPtr<ULimenInventoryComponent> Destination;
	/** Slot inventory used for equipment lifecycle tests. */
	UPROPERTY()
	TObjectPtr<ULimenSlotInventoryComponent> Slots;
	/** First replicated test item. */
	UPROPERTY(Replicated)
	TObjectPtr<ALimenNetworkTestItem> First;
	/** Second replicated test item. */
	UPROPERTY(Replicated)
	TObjectPtr<ALimenNetworkTestItem> Second;
	/** Server-controlled stage used to coordinate network test progress. */
	UPROPERTY(Replicated)
	int32 Stage = 0;
};

/** Owner-relevant network peer that acknowledges server test stages. */
UCLASS(NotBlueprintable, Transient)
class ALimenNetworkTestPeer : public AActor
{
	GENERATED_BODY()

public:
	/** Enables owner-only replication for the peer actor. */
	ALimenNetworkTestPeer();

	/** Most recent stage acknowledged by this peer. */
	UPROPERTY()
	int32 AcknowledgedStage = 0;
	/** Reports a completed transport stage to the server. */
	UFUNCTION(Server, Reliable)
	void ServerAcknowledge(int32 Stage);
};