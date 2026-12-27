# Upgrades

## Prerequisites
- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"LimenUpgrades"` to your `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "LimenUpgrades" });
  ```
- **Required Setup:** Two `UCurveFloat` assets, keyed by level number:
  - A cost curve. The key at `1` is the price of the first purchase.
  - A value curve. The key at `1` is the value granted by the first purchase.

## Minimal C++ Integration

<warning>
<p><code>ULimenUpgrade</code> is marked <b>work in progress</b> in its header: it may be broken or only partially implemented.</p>
</warning>

The player state owns both the wallet and one upgrade instance.

### 1. Include the Required Headers
```cpp
#include "Components/LimenCreditsComponent.h"
#include "Upgrades/LimenUpgrade.h"
```

### 2. Define the Upgrade Effect

`MyHealthUpgrade.h`

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Upgrades/LimenUpgrade.h"
#include "MyHealthUpgrade.generated.h"

UCLASS()
class UMyHealthUpgrade : public ULimenUpgrade
{
	GENERATED_BODY()

protected:
	virtual void ProcessUpgradeInternal(AController* InController, APawn* InPawn, float NewUpgradeValue) override;
};
```

`MyHealthUpgrade.cpp`

```cpp
#include "MyHealthUpgrade.h"

#include "GameFramework/Pawn.h"

void UMyHealthUpgrade::ProcessUpgradeInternal(AController* InController, APawn* InPawn, float NewUpgradeValue)
{
	// Runs on the server and on clients.
	if (InPawn && InPawn->HasAuthority())
	{
		// Apply the new value to your own health component here.
		UE_LOG(LogTemp, Log, TEXT("New max health: %f"), NewUpgradeValue);
	}
}
```

Create a Blueprint child of `UMyHealthUpgrade` and assign **Cost Function**, **Upgrade Function**, **Max Level**, name, and description in its class defaults.

### 3. Core Usage

`MyPlayerState.h`

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "MyPlayerState.generated.h"

class ULimenCreditsComponent;
class ULimenUpgrade;

UCLASS()
class AMyPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	AMyPlayerState();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Server only. */
	bool TryBuyHealthUpgrade();

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<ULimenCreditsComponent> Credits;

	UPROPERTY(EditDefaultsOnly)
	TSubclassOf<ULimenUpgrade> HealthUpgradeClass;

	UPROPERTY(ReplicatedUsing = OnRep_HealthUpgrade)
	TObjectPtr<ULimenUpgrade> HealthUpgrade;

	UFUNCTION()
	void OnRep_HealthUpgrade();

	UFUNCTION()
	void HandleUpgradeApplied(ULimenUpgrade* Upgrade);
};
```

`MyPlayerState.cpp`

```cpp
#include "MyPlayerState.h"

#include "Components/LimenCreditsComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Net/UnrealNetwork.h"
#include "Upgrades/LimenUpgrade.h"

AMyPlayerState::AMyPlayerState()
{
	bReplicateUsingRegisteredSubObjectList = true;
	Credits = CreateDefaultSubobject<ULimenCreditsComponent>(TEXT("Credits"));
}

void AMyPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AMyPlayerState, HealthUpgrade);
}

void AMyPlayerState::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority() && HealthUpgradeClass)
	{
		// The outer must be the actor so that RPCs can be routed.
		HealthUpgrade = NewObject<ULimenUpgrade>(this, HealthUpgradeClass);
		AddReplicatedSubObject(HealthUpgrade);
		HealthUpgrade->OnUpgradeApplied.AddUniqueDynamic(this, &ThisClass::HandleUpgradeApplied);

		Credits->DepositCredits(1000);
	}
}

bool AMyPlayerState::TryBuyHealthUpgrade()
{
	AController* Controller = Cast<AController>(GetOwner());
	APawn* Pawn = GetPawn();

	if (!HasAuthority() || !HealthUpgrade)
	{
		return false;
	}

	// ProcessUpgrade returns nothing, so detect success through the level.
	const int32 PreviousLevel = HealthUpgrade->GetCurrentUpgradeLevel();
	HealthUpgrade->ProcessUpgrade(Controller, Pawn, Credits);
	return HealthUpgrade->GetCurrentUpgradeLevel() > PreviousLevel;
}

void AMyPlayerState::OnRep_HealthUpgrade()
{
	if (HealthUpgrade)
	{
		HealthUpgrade->OnUpgradeApplied.AddUniqueDynamic(this, &ThisClass::HandleUpgradeApplied);
	}
}

void AMyPlayerState::HandleUpgradeApplied(ULimenUpgrade* Upgrade)
{
	UE_LOG(LogTemp, Log, TEXT("Upgrade level: %d"), Upgrade->GetCurrentUpgradeLevel());
}
```

In a Blueprint child of `AMyPlayerState`, set **Health Upgrade Class** to your upgrade Blueprint and use that child as the game mode's **Player State Class**. Call `TryBuyHealthUpgrade` from a `Server` RPC.

## Verification

With a cost of `200` and a value of `125` at level `1`:

1. `TryBuyHealthUpgrade()` returns `true`.
2. The log shows `New max health: 125.000000` and then `Upgrade level: 1`.
3. The wallet drops from `1000` to `800`.
4. Once `MaxLevel` is reached, further calls return `false`.

The automation test `Limen.Upgrades.PurchaseAndLimits` covers the purchase rules.

## Common Pitfalls

- **Missing curves.** `CanApplyUpgrade` returns `false` until both are assigned. Calling `GetCost` or `GetUpgradeValue` directly without them crashes.
- **Wrong outer.** An upgrade not outered to an actor cannot send its multicast to clients.
- **Not registered for replication.** Without `AddReplicatedSubObject`, clients never receive the instance or its level.
- **No pawn.** The purchase is rejected while the player has no possessed pawn.
- **Silent rejection.** `ProcessUpgrade` does nothing when the purchase is not allowed. Use `CanApplyUpgrade` to enable or disable a buy button. See [Architecture: Upgrades](limen-upgrades-system-upgrades.md).
- **Effect runs everywhere.** Gate authoritative changes with `HasAuthority()`, and expect `InPawn` to be null on a client that has not received the pawn.
- **Old level during the effect.** `GetCurrentUpgradeLevel()` has not advanced yet on the server inside `ProcessUpgradeInternal`.

## Next Steps
* [Architecture: Upgrades](limen-upgrades-system-upgrades.md)
* [`ULimenUpgrade` API Reference](limen-upgrades-api-ulimen-upgrade.md)
* [Upgrade Shop](limen-upgrades-quickstart-upgrade-shop.md)
