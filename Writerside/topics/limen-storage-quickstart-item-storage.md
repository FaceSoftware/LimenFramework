# Item Storage

## Prerequisites
- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"LimenStorage"` to your module's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "LimenStorage" });
  ```
- **Required Setup:** None. There are no Gameplay Tags, project settings, or data assets. `ULimenSaveSubsystem` from `LimenSaveSystem` must be available.

## Minimal C++ Integration

The examples assume a game module named `MyGame`. They show `Static` storage for options, `Dynamic` storage for collectibles, and per-player storage.

### 1. Include the Required Headers
```cpp
#include "LimenStorageItem.h"
#include "LimenStorageSubsystem.h"
```

### 2. Core Usage

#### Static storage: fixed set of options

`MyOptionsStorage.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "LimenStorageItem.h"
#include "LimenStorageSubsystem.h"
#include "MyOptionsStorage.generated.h"

UCLASS()
class UMyVolumeOption : public ULimenStorageItem
{
	GENERATED_BODY()

public:
	UMyVolumeOption()
	{
		DevelopmentName = TEXT("opt_volume");
		Category = NSLOCTEXT("MyGame", "AudioCategory", "Audio");
		DisplayName = NSLOCTEXT("MyGame", "VolumeName", "Volume");
	}

	UPROPERTY(SaveGame)
	float Value = 1.f;
};

UCLASS()
class UMyOptionsStorage : public ULimenGameInstanceStorageSubsystem
{
	GENERATED_BODY()

public:
	UMyOptionsStorage();
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	UFUNCTION(BlueprintCallable, Category="My Game|Options")
	void SetVolume(float NewValue);
};
```

`MyOptionsStorage.cpp`:

```cpp
#include "MyOptionsStorage.h"

UMyOptionsStorage::UMyOptionsStorage()
{
	SaveDataName = TEXT("MyGame_Options");
}

void UMyOptionsStorage::Initialize(FSubsystemCollectionBase& Collection)
{
	// Register items first: Super::Initialize reads the slot and loads into them.
	AddItem(NewObject<UMyVolumeOption>(this));

	Super::Initialize(Collection);
}

void UMyOptionsStorage::SetVolume(float NewValue)
{
	if (UMyVolumeOption* Option = GetItem<UMyVolumeOption>())
	{
		Option->Value = NewValue;
		Save();
	}
}
```

#### Dynamic storage: collectibles

`MyCollectionStorage.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "LimenStorageItem.h"
#include "LimenStorageSubsystem.h"
#include "MyCollectionStorage.generated.h"

UCLASS()
class UMyRelic : public ULimenStorageItem
{
	GENERATED_BODY()

public:
	UMyRelic()
	{
		DevelopmentName = TEXT("relic_ancient");
		Category = NSLOCTEXT("MyGame", "RelicCategory", "Relics");
		DisplayName = NSLOCTEXT("MyGame", "RelicName", "Ancient Relic");
	}

	UPROPERTY(SaveGame)
	int32 TimesExamined = 0;
};

UCLASS()
class UMyCollectionStorage : public ULimenGameInstanceStorageSubsystem
{
	GENERATED_BODY()

public:
	UMyCollectionStorage();

	UFUNCTION(BlueprintCallable, Category="My Game|Collection")
	UMyRelic* Unlock(TSubclassOf<UMyRelic> RelicClass);
};
```

`MyCollectionStorage.cpp`:

```cpp
#include "MyCollectionStorage.h"

UMyCollectionStorage::UMyCollectionStorage()
{
	StorageType = EStorageType::Dynamic;
	SaveDataName = TEXT("MyGame_Collection");
}

UMyRelic* UMyCollectionStorage::Unlock(TSubclassOf<UMyRelic> RelicClass)
{
	if (!RelicClass || RelicClass->HasAnyClassFlags(CLASS_Abstract))
	{
		return nullptr;
	}

	// The storage only rejects the same pointer twice, so check by class here.
	if (UMyRelic* Existing = GetItem<UMyRelic>(RelicClass.Get()))
	{
		return Existing;
	}

	UMyRelic* Relic = NewObject<UMyRelic>(this, RelicClass);
	AddItem(Relic);
	Save();
	return Relic;
}
```

#### Using the storage

Call this from any actor, for example a pickup, at or after `BeginPlay`:

```cpp
#include "Engine/GameInstance.h"
#include "MyCollectionStorage.h"

// Inside an AActor member function
if (UGameInstance* GameInstance = GetGameInstance())
{
	if (UMyCollectionStorage* Collection = GameInstance->GetSubsystem<UMyCollectionStorage>())
	{
		Collection->Unlock(UMyRelic::StaticClass());

		for (const FText& Category : Collection->GetCategoriesInAlphabeticalOrder())
		{
			for (const UMyRelic* Relic : Collection->GetAllItemsOfCategory<UMyRelic>(Category))
			{
				UE_LOG(LogTemp, Log, TEXT("%s: %s"), *Category.ToString(), *Relic->GetDisplayName().ToString());
			}
		}
	}
}
```

#### Per-player storage

Derive from `ULimenLocalPlayerStorageSubsystem` to give each local player their own items. Leave `SaveDataName` empty: the adapter then builds a separate slot name per player.

`MyPlayerStorage.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "LimenStorageSubsystem.h"
#include "MyPlayerStorage.generated.h"

UCLASS()
class UMyPlayerStorage : public ULimenLocalPlayerStorageSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
};
```

`MyPlayerStorage.cpp`:

```cpp
#include "MyPlayerStorage.h"
#include "MyOptionsStorage.h" // UMyVolumeOption

void UMyPlayerStorage::Initialize(FSubsystemCollectionBase& Collection)
{
	AddItem(NewObject<UMyVolumeOption>(this));

	Super::Initialize(Collection);
}
```

Get it from the player's `ULocalPlayer`:

```cpp
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "MyPlayerStorage.h"

// Inside an APlayerController member function
if (ULocalPlayer* LocalPlayer = GetLocalPlayer())
{
	if (UMyPlayerStorage* Storage = LocalPlayer->GetSubsystem<UMyPlayerStorage>())
	{
		UE_LOG(LogTemp, Log, TEXT("Saved data found: %s"), Storage->HasSavedData() ? TEXT("yes") : TEXT("no"));
	}
}
```

If you set your own slot name, add something that identifies the player, such as `GetLocalPlayerChecked()->GetPlatformUserId().GetInternalId()`, or all local players write to the same slot.

## Verification

1. Start a Play In Editor session. With no earlier save, `HasSavedData()` returns `false` and the slots `MyGame_Options` and `MyGame_Collection` are written. On desktop, look under `Saved/SaveGames/`.
2. Call `SetVolume(0.5f)` and `Unlock(UMyRelic::StaticClass())`, then stop the session.
3. Start again. `HasSavedData()` returns `true`, the volume option holds `0.5`, and `GetItems<UMyRelic>()` returns one relic.
4. Check the Output Log for `LogLimenStorage` warnings and errors. A correct setup produces none.

The module's own tests run from the Automation window or with the console command `Automation RunTests Limen.Storage`.

## Common Pitfalls

* **Adding `Static` items after `Super::Initialize`.** The saved values are not loaded into them, and teardown then saves their defaults over the stored data.
* **Keeping item pointers across a `Dynamic` `Load()`.** Loading creates new instances. Query the storage again.
* **Calling `Load()` with unsaved changes.** It restores the last in-memory snapshot, not the disk file. In `Dynamic` storage, relics added since that snapshot are dropped.
* **Pre-filling `Dynamic` storage in `Initialize`.** Once a save exists, its contents replace the saveable items you registered.
* **Forgetting `UPROPERTY(SaveGame)`.** Mark every value that must persist, as the examples do. In Blueprint item classes, enable **SaveGame** on the variable.
* **Two `Static` items of one class.** Give each a unique, non-empty `DevelopmentName`. If only one of them can be loaded, it receives both records. See [Limitations](limen-storage-system-item-storage.md#limitations-edge-cases).
* **Ignoring the "cannot be loaded as storage data" error.** The slot is left untouched and nothing is persisted until you delete it or use another name.
* **Relying on the default slot name.** It changes when the subsystem class is renamed or moved.
* **Treating `HasSavedData()` as "a file exists now".** It reports whether initialization found usable storage data.
* **Assuming `Save()` succeeded.** It returns nothing. A failed write only logs a warning.
* **Instantiating the base classes.** `ULimenStorageItem` and both storage subsystem classes are abstract.

<!-- TODO: verify which properties FObjectSaveData serializes (SaveGame only or all) -->

## Next Steps
* [Architecture: Item Storage](limen-storage-system-item-storage.md)
* [`FLimenStorageSubsystem` API Reference](limen-storage-api-flimen-storage-subsystem.md)
* [Module Overview](limen-storage-overview.md)
