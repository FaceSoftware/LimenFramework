// Copyright FaceSoftware. All Rights Reserved.

#pragma once

#include "Components/LimenCreditsComponent.h"
#include "Components/LimenUpgradeShopComponent.h"
#include "Curves/CurveFloat.h"
#include "Upgrades/LimenUpgrade.h"
#include "LimenUpgradeTestTypes.generated.h"

UCLASS(Transient)
class ULimenUpgradeTestCredits : public ULimenCreditsComponent
{
	GENERATED_BODY()

public:
	void AllowNegativeBalance() { bAllowNegativeBalance = true; }
};

UCLASS(Transient)
class ULimenUpgradeTestUpgrade : public ULimenUpgrade
{
	GENERATED_BODY()

public:
	void Configure(UCurveFloat* Cost, UCurveFloat* Value, int32 Limit = 0)
	{
		CostFunction = Cost;
		UpgradeFunction = Value;
		MaxLevel = Limit;
	}

	int32 AppliedCount = 0;
	float AppliedValue = 0.f;

protected:
	virtual void ProcessUpgradeInternal(AController* InController, APawn* InPawn, float NewUpgradeValue) override
	{
		++AppliedCount;
		AppliedValue = NewUpgradeValue;
	}
};

UCLASS(Transient)
class ULimenUpgradeTestShop : public ULimenUpgradeShopComponent
{
	GENERATED_BODY()

public:
	void Configure(const TArray<TSubclassOf<ULimenUpgrade>>& Upgrades, bool bLimited, int32 Quantity)
	{
		AllUpgrades = Upgrades;
		bOnlyAllowSpecificQuantity = bLimited;
		QuantityAvailable = Quantity;
	}
};