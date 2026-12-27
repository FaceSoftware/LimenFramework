# Atomic Spawning

## Prerequisites

- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"LimenManagedSpawns"` and the modules its headers rely on to your target's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "LimenCore", "LimenManagedSpawns" });
  ```
- **Spawner volumes in the level:** at least one `ULimenAtomicSpawner`. For this example, set up at least **three** volumes with the component tag `Loot`:
  1. Add a `LimenAtomicSpawner` component to an actor Blueprint, or place a `LimenAtomicSpawnerActor` in the level.
  2. Resize the **Box Extent** to cover the spawn area, above the floor.
  3. Under the component's **Component Tags**, add `Loot`. Use the component tags, not the actor tags.

## Minimal C++ Integration

The manager never spawns on its own. This example subclasses it and spawns when play begins.

### 1. Include the Required Headers

```cpp
#include "Managers/LimenAtomicSpawnManager.h"
#include "Components/LimenAtomicSpawner.h" // only needed to use a volume directly
```

### 2. Core Usage

`LootSpawnManager.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Managers/LimenAtomicSpawnManager.h"
#include "LootSpawnManager.generated.h"

UCLASS()
class ALootSpawnManager : public ALimenAtomicSpawnManager
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;

	/** Class used by the request that is built in code. */
	UPROPERTY(EditDefaultsOnly, Category="Loot")
	TSubclassOf<AActor> CoinClass;
};
```

`LootSpawnManager.cpp`:

```cpp
#include "LootSpawnManager.h"

void ALootSpawnManager::BeginPlay()
{
	Super::BeginPlay();

	if (!HasAuthority())
	{
		return;
	}

	// Entries from "Spawn Parameters" in the Blueprint class defaults.
	const TArray<AActor*> Configured = SpawnItems();

	// An entry built at runtime: 10 coins, at most 4 per volume, so 3 or more volumes are required.
	FAtomicSpawnParameters Coins;
	Coins.ActorClass = CoinClass;
	Coins.SpawnTag = TEXT("Loot");
	Coins.TotalAmount = 10;
	Coins.bUseMaxAmountPerSpawner = true;
	Coins.MinAmountPerSpawner = 1;
	Coins.MaxAmountPerSpawner = 4;
	Coins.bSnapToFloor = true;

	const TArray<AActor*> SpawnedCoins = SpawnItems({ Coins });

	UE_LOG(LogTemp, Log, TEXT("Spawned %d configured actors and %d coins"), Configured.Num(), SpawnedCoins.Num());
}
```

Then:

1. Create a Blueprint subclass of `LootSpawnManager`.
2. In its class defaults, set **Coin Class** and, optionally, add entries under **Spawn Parameters**.
3. Put one instance of the Blueprint in the level.

<!-- TODO: verify that ALimenGameplayManager (LimenCore module) allows its subclasses to be placed in a level; otherwise spawn the manager with UWorld::SpawnActor -->

### 3. Spawning in One Volume

To skip the manager and fill a single volume, call `SpawnItem` on the component. Finding the component works both for `ALimenAtomicSpawnerActor`, whose component member is protected, and for your own actors.

```cpp
#include "Components/LimenAtomicSpawner.h"

void SpawnInVolume(const AActor* VolumeOwner, const TSubclassOf<AActor> ItemClass)
{
	if (ULimenAtomicSpawner* Spawner = VolumeOwner->FindComponentByClass<ULimenAtomicSpawner>())
	{
		const TArray<AActor*> Spawned = Spawner->SpawnItem(ItemClass, 3, true);
		UE_LOG(LogTemp, Log, TEXT("Spawned %d, volume total %d"), Spawned.Num(), Spawner->GetSpawnedItemsCount());
	}
}
```

## Verification

- Play in the editor. The log shows `10` coins, and they appear on the floor inside the `Loot` volumes.
- No volume holds more than 4 of the coins.
- To check the failure path, leave only two tagged volumes. The editor logs `Unable to spawn all items of class: ...` and the call for the coins returns an empty array.

## Common Pitfalls

- **Nothing calls `SpawnItems` for you.** Placing a manager in the level is not enough.
- **Capacity:** with the cap enabled, matching volumes × `MaxAmountPerSpawner` must be at least `TotalAmount`. The defaults allow one actor per volume.
- **Tags:** a request with `SpawnTag` left as `None` only matches volumes that have no component tags.
- **One bad entry:** in the editor it cancels every entry of that call. In packaged builds only that entry is skipped, with no log.
- **Spawn collision:** actors always spawn with `AdjustIfPossibleButAlwaysSpawn`, whatever their class specifies. In a crowded volume they can end up overlapping.
- **Minimum of zero:** the editor accepts `0` for **Min Amount Per Spawner**, but the entry is then invalid.
- **Runtime volumes:** for a component created with `NewObject`, call `RegisterComponent()` and `Activate()` before requesting a spawn.
- **Timing:** volumes in streaming levels that are not loaded yet cannot be found.
- **Rotated volumes:** actors can appear outside the rotated box.

## Next Steps

* [Architecture: Atomic Spawning](limen-managed-spawns-system-atomic-spawning.md)
* [`ALimenAtomicSpawnManager` API Reference](limen-managed-spawns-api-alimen-atomic-spawn-manager.md)
* [Module Overview](limen-managed-spawns-overview.md)
