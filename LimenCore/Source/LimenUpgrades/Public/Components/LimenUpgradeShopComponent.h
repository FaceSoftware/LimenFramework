// Copyright FaceSoftware. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/DataTable.h"
#include "Net/Serialization/FastArraySerializer.h"
#include "Network/LimenNetworkUtils.h"
#include "LimenUpgradeShopComponent.generated.h"

struct FLimenUpgradeArray;
class AController;
class ULimenCreditsComponent;
class APlayerState;
class ULimenUpgrade;


USTRUCT()
/** Replicated catalog entry for one upgrade offer. */
struct FLimenUpgradeArrayItem : public FFastArraySerializerItem
{
	GENERATED_BODY()

	UPROPERTY()
	/** Upgrade class represented by this offer. */
	TSubclassOf<ULimenUpgrade> Upgrade;

	/** Constructs an empty offer entry. */
	FLimenUpgradeArrayItem() = default;
};

USTRUCT()
/** Fast-array container that replicates the current upgrade offers. */
struct FLimenUpgradeArray : public FFastArraySerializer
{
	GENERATED_BODY()

	UPROPERTY()
	/** Replicated offer entries. */
	TArray<FLimenUpgradeArrayItem> Items;

	/** Constructs an empty replicated offer list. */
	FLimenUpgradeArray() = default;

	/** Serializes offer changes using Unreal's fast-array delta mechanism. */
	bool NetDeltaSerialize(FNetDeltaSerializeInfo& DeltaParms)
	{
		return FastArrayDeltaSerialize<FLimenUpgradeArrayItem, FLimenUpgradeArray>(Items, DeltaParms,* this);
	}
};
DECLARE_STRUCT_OPS_TYPE_TRAITS(FLimenUpgradeArray)


/** Signals that the shop's available upgrade offers have changed. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FShopRerollDelegate, ULimenUpgradeShopComponent*, UpgradeShopComponent, const TArray<TSubclassOf<ULimenUpgrade>>&, UpgradesReroll);

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
/** Replicated upgrade shop that generates offers and supports paid rerolls. */
class LIMENUPGRADES_API ULimenUpgradeShopComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Broadcast when the set of available offers changes. */
	UPROPERTY(BlueprintAssignable)
	FShopRerollDelegate OnShopUpdated;

	/** Creates a replicated shop with its default offer configuration. */
	ULimenUpgradeShopComponent();
	/** Registers shop state for replication. */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Generates and returns the current available offers. OnShopUpdated listeners must not call this from the callback. */
	const TArray<TSubclassOf<ULimenUpgrade>>& GenerateAvailableUpgrades();
	/** Returns the configured upgrade catalog. */
	const TArray<TSubclassOf<ULimenUpgrade>>& GetAllUpgrades() const;
	/** Reports whether the supplied wallet can afford a reroll. */
	UFUNCTION(BlueprintCallable)
	bool CanRerollShop(const ULimenCreditsComponent* CreditsComponent) const;
	/** Charges for and generates a new set of offers. */
	void RerollShop(ULimenCreditsComponent* CreditsComponent);
	/** Returns the configured reroll price. */
	UFUNCTION(BlueprintCallable, Category="Upgrades")
	int32 GetRerollCost() const;
	/** Regenerates offers without charging the reroll price. */
	UFUNCTION(BlueprintCallable)
	void UpdateShop();

protected:
	/** Whether generated offers are limited to a configured count. */
	UPROPERTY(EditDefaultsOnly, Category="Upgrades", BlueprintReadOnly, meta=(InlineEditConditionToggle))
	bool bOnlyAllowSpecificQuantity;

	/** Maximum number of offers when the quantity limit is enabled. */
	UPROPERTY(EditDefaultsOnly, Category="Upgrades", BlueprintReadOnly, meta=(ClampMin="1", EditCondition="bOnlyAllowSpecificQuantity"))
	int32 QuantityAvailable;

	/** Credit charge applied for each reroll. Push-based: runtime changes must mark the property dirty. */
	UPROPERTY(Replicated, EditDefaultsOnly, Category="Upgrades", BlueprintReadOnly, meta=(ClampMin="0"))
	int32 RerollCost;

	/** Upgrade classes eligible to appear in the shop. */
	UPROPERTY(EditDefaultsOnly, Category="Upgrades", BlueprintReadOnly)
	TArray<TSubclassOf<ULimenUpgrade>> AllUpgrades;

	/** Rebuilds the local offer cache and notifies listeners. */
	virtual void ShopUpdated();

private:
	/** Replicated fast-array representation of the limited offers. */
	UPROPERTY(ReplicatedUsing="OnRep_LimitedAvailableUpgrades")
	mutable FLimenUpgradeArray ReplicatedLimitedAvailableUpgrades;
	/** Local cache of the currently available offers. */
	UPROPERTY(BlueprintReadOnly, meta=(AllowPrivateAccess=true))
	mutable TArray<TSubclassOf<ULimenUpgrade>> LimitedAvailableUpgrades;

	/** Number of rerolls performed by this shop. */
	UPROPERTY(Replicated)
	int32 Rerolls;
	
	/** Selects offers and updates the replicated and local lists. */
	void UpdateShopInternal() const;

	/** Refreshes local offers when replicated offers arrive. */
	UFUNCTION()
	void OnRep_LimitedAvailableUpgrades();
};
