// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/LimenInventoryComponent.h"
#include "Components/LimenSlotInventoryComponent.h"
#include "Interfaces/LimenSlotInventoryItem.h"
#include "Items/LimenItemBase.h"
#include "LimenInventoryNetworkTestTypes.generated.h"

UCLASS(NotBlueprintable, Transient)
class ALimenNetworkTestItem : public ALimenItemBase
{
	GENERATED_BODY()

public:
	ALimenNetworkTestItem();
};

UCLASS(NotBlueprintable, Transient)
class ALimenNetworkTestDerivedItem : public ALimenNetworkTestItem
{
	GENERATED_BODY()
};

UCLASS(NotBlueprintable, Transient)
class ALimenNetworkTestSlotItem : public ALimenNetworkTestItem, public ILimenSlotInventoryItem
{
	GENERATED_BODY()

public:
	virtual TArray<FName> CompatibleSlots() const override { return {TEXT("Left"), TEXT("Right")}; }
	virtual FName DefaultSlot() const override { return TEXT("Left"); }
};

UCLASS(NotBlueprintable, Transient)
class ALimenNetworkTestDerivedSlotItem : public ALimenNetworkTestSlotItem
{
	GENERATED_BODY()
};

UCLASS(NotBlueprintable, Transient)
class ALimenNetworkTestInventory : public AActor
{
	GENERATED_BODY()

public:
	ALimenNetworkTestInventory();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY()
	TObjectPtr<ULimenInventoryComponent> Source;
	UPROPERTY()
	TObjectPtr<ULimenInventoryComponent> Destination;
	UPROPERTY()
	TObjectPtr<ULimenSlotInventoryComponent> Slots;
	UPROPERTY(Replicated)
	TObjectPtr<ALimenNetworkTestItem> First;
	UPROPERTY(Replicated)
	TObjectPtr<ALimenNetworkTestItem> Second;
	UPROPERTY(Replicated)
	int32 Stage = 0;
};

UCLASS(NotBlueprintable, Transient)
class ALimenNetworkTestPeer : public AActor
{
	GENERATED_BODY()

public:
	ALimenNetworkTestPeer();

	UPROPERTY()
	int32 AcknowledgedStage = 0;
	UFUNCTION(Server, Reliable)
	void ServerAcknowledge(int32 Stage);
};