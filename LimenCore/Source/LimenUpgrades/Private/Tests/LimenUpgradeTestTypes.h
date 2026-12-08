// Copyright FaceSoftware. All Rights Reserved.

#pragma once

#include "Components/LimenCreditsComponent.h"
#include "Components/LimenUpgradeShopComponent.h"
#include "Curves/CurveFloat.h"
#include "Upgrades/LimenUpgrade.h"
#include "LimenUpgradeTestTypes.generated.h"

/** Credits fixture exposing the protected negative-balance setting. */
UCLASS(Transient)
class ULimenUpgradeTestCredits : public ULimenCreditsComponent
{
	GENERATED_BODY()

public:
	/** Enables negative balances for validation of invalid withdrawals. */
	void AllowNegativeBalance() { bAllowNegativeBalance = true; }
};

/** Upgrade fixture that records the value applied by a purchase. */
UCLASS(Transient)
class ULimenUpgradeTestUpgrade : public ULimenUpgrade
{
	GENERATED_BODY()

public:
	/** Supplies cost/value curves and an optional maximum level. */
	void Configure(UCurveFloat* Cost, UCurveFloat* Value, int32 Limit = 0)
	{
		CostFunction = Cost;
		UpgradeFunction = Value;
		MaxLevel = Limit;
	}

	/** Number of times the test upgrade has been applied. */
	int32 AppliedCount = 0;
	/** Most recent value passed to the upgrade implementation. */
	float AppliedValue = 0.f;

protected:
	/** Records a successful upgrade application for assertions. */
	virtual void ProcessUpgradeInternal(AController* InController, APawn* InPawn, float NewUpgradeValue) override
	{
		++AppliedCount;
		AppliedValue = NewUpgradeValue;
	}
};

/** Shop fixture exposing catalog and quantity configuration. */
UCLASS(Transient)
class ULimenUpgradeTestShop : public ULimenUpgradeShopComponent
{
	GENERATED_BODY()

public:
	/** Configures the available catalog and whether its quantity is limited. */
	void Configure(const TArray<TSubclassOf<ULimenUpgrade>>& Upgrades, bool bLimited, int32 Quantity)
	{
		AllUpgrades = Upgrades;
		bOnlyAllowSpecificQuantity = bLimited;
		QuantityAvailable = Quantity;
	}
};