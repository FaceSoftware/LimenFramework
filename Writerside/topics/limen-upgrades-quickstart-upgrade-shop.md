# Upgrade Shop

## Prerequisites
- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"LimenUpgrades"` to your `.Build.cs`. It passes on the `NetCore` and `LimenCore` headers that the shop header includes:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "LimenUpgrades" });
  ```
- **Required Setup:** One or more `ULimenUpgrade` subclasses for the catalog (see [Upgrades](limen-upgrades-quickstart-upgrades.md)), and a `ULimenCreditsComponent` to pay for rerolls (see [Credits](limen-upgrades-quickstart-credits.md)).

## Minimal C++ Integration

A replicated shop actor that stocks itself and supports paid rerolls.

### 1. Include the Required Headers
```cpp
#include "Components/LimenCreditsComponent.h"
#include "Components/LimenUpgradeShopComponent.h"
#include "Upgrades/LimenUpgrade.h"
```

### 2. Core Usage

`MyShopActor.h`

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MyShopActor.generated.h"

class ULimenCreditsComponent;
class ULimenUpgrade;
class ULimenUpgradeShopComponent;

UCLASS()
class AMyShopActor : public AActor
{
	GENERATED_BODY()

public:
	AMyShopActor();

	virtual void PostInitializeComponents() override;

	/** Server only. */
	bool TryReroll(ULimenCreditsComponent* Credits);

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<ULimenUpgradeShopComponent> Shop;

	UFUNCTION()
	void HandleShopUpdated(ULimenUpgradeShopComponent* UpgradeShopComponent,
		const TArray<TSubclassOf<ULimenUpgrade>>& UpgradesReroll);
};
```

`MyShopActor.cpp`

```cpp
#include "MyShopActor.h"

#include "Components/LimenCreditsComponent.h"
#include "Components/LimenUpgradeShopComponent.h"
#include "Upgrades/LimenUpgrade.h"

AMyShopActor::AMyShopActor()
{
	bReplicates = true;
	bAlwaysRelevant = true;
	Shop = CreateDefaultSubobject<ULimenUpgradeShopComponent>(TEXT("Shop"));
}

void AMyShopActor::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	// Bind before BeginPlay so clients do not miss the first replicated offers.
	Shop->OnShopUpdated.AddUniqueDynamic(this, &ThisClass::HandleShopUpdated);
}

void AMyShopActor::BeginPlay()
{
	Super::BeginPlay();

	// The component does not stock itself.
	if (HasAuthority())
	{
		Shop->UpdateShop();
	}
}

bool AMyShopActor::TryReroll(ULimenCreditsComponent* Credits)
{
	// RerollShop returns nothing, so test first to report the result.
	if (!HasAuthority() || !Shop->CanRerollShop(Credits))
	{
		return false;
	}

	Shop->RerollShop(Credits);
	return true;
}

void AMyShopActor::HandleShopUpdated(ULimenUpgradeShopComponent* UpgradeShopComponent,
	const TArray<TSubclassOf<ULimenUpgrade>>& UpgradesReroll)
{
	for (const TSubclassOf<ULimenUpgrade>& Offer : UpgradesReroll)
	{
		UE_LOG(LogTemp, Log, TEXT("Offer: %s"), *GetNameSafe(Offer.Get()));
	}
}
```

### 3. Configure and Place

1. Create a Blueprint child of `AMyShopActor`.
2. Select the **Shop** component and fill **All Upgrades** with your upgrade classes.
3. Adjust **Quantity Available** and **Reroll Cost** if needed.
4. Place the actor in the level.

To buy an offer, pass the chosen class to your own server logic, create or reuse an instance for that player, and follow the [Upgrades](limen-upgrades-quickstart-upgrades.md) purchase flow.

## Verification

1. On begin play the server logs `Offer:` once per offer: four with the defaults, or fewer if the catalog is smaller.
2. `TryReroll` with fewer than `500` credits returns `false`.
3. `TryReroll` with enough credits returns `true`, reduces the wallet by `500`, and logs a new set.
4. A connected client logs the same classes, not necessarily in the same order.

The automation tests `Limen.Upgrades.Shop.Generation` and `Limen.Upgrades.Shop.RerollAffordability` cover the server-side rules.

## Common Pitfalls

- **Empty shop.** Nothing is generated until the server asks, and an empty catalog yields no offers.
- **Using `GenerateAvailableUpgrades` to read current offers** draws new ones and fires `OnShopUpdated`. Cache the list from the delegate.
- **Changing offers from inside `OnShopUpdated`** re-enters the handler. Do not call `GenerateAvailableUpgrades` or `UpdateShop` there.
- **Calling `RerollShop` without enough credits** does nothing and reports nothing.
- **Client-side calls** to `UpdateShop` or `RerollShop` assert. Send a `Server` RPC from an actor the client owns, not from the placed shop.
- **Runtime price changes.** `RerollCost` uses push-model replication. A subclass that changes it must mark the property dirty, or clients can keep the old price.
- **Maxed upgrades remain in the catalog.** Check `CanApplyUpgrade` on the player's instance before enabling a buy button.

## Next Steps
* [Architecture: Upgrade Shop](limen-upgrades-system-upgrade-shop.md)
* [`ULimenUpgradeShopComponent` API Reference](limen-upgrades-api-ulimen-upgrade-shop-component.md)
* [Module Overview](limen-upgrades-overview.md)
