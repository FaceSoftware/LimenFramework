# Object and Actor Serialization

## Prerequisites
- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"LimenSaveSystem"` to `PublicDependencyModuleNames` (or `PrivateDependencyModuleNames`) in your target's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "LimenSaveSystem" });
  ```

## Minimal C++ Integration

The example saves a door actor, then applies the records to the actors in a world. Replace `MYGAME_API` with your module's API macro.

### 1. Include the Required Headers
```cpp
#include "Interfaces/LimenSaveObjectInterface.h"
#include "SaveGames/LimenSaveData.h"
```

### 2. Make an Actor Saveable

`SaveableDoor.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interfaces/LimenSaveObjectInterface.h"
#include "SaveableDoor.generated.h"

UCLASS()
class MYGAME_API ASaveableDoor : public AActor, public ILimenSaveObjectInterface
{
	GENERATED_BODY()

public:
	ASaveableDoor();

	virtual bool ShouldSaveData() const override { return true; }
	virtual bool ShouldLoadData() const override { return true; }
	virtual void PreDataSaved() override {}
	virtual void PostDataSaved() override {}
	virtual void PreDataLoaded() override {}
	virtual void PostDataLoaded() override;
	virtual FName GetUniqueDeterministicId() const override;

	UPROPERTY(EditInstanceOnly, SaveGame, Category = "Save")
	FName SaveId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Door")
	bool bIsOpen = false;
};
```

`SaveableDoor.cpp`:

```cpp
#include "SaveableDoor.h"

#include "Components/SceneComponent.h"

ASaveableDoor::ASaveableDoor()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ASaveableDoor::PostDataLoaded()
{
	SetActorEnableCollision(!bIsOpen);
}

FName ASaveableDoor::GetUniqueDeterministicId() const
{
	return SaveId.IsNone() ? GetFName() : SaveId;
}
```

### 3. Capture and Restore

The module has no capture loop, so write one:

```cpp
#include "EngineUtils.h"
#include "Interfaces/LimenSaveObjectInterface.h"
#include "SaveGames/LimenSaveData.h"

ULimenSaveData* CaptureWorld(UWorld* World)
{
	ULimenSaveData* SaveData = NewObject<ULimenSaveData>();

	for (TActorIterator<AActor> It(World); It; ++It)
	{
		const ILimenSaveObjectInterface* Saveable = Cast<ILimenSaveObjectInterface>(*It);
		if (Saveable && Saveable->ShouldSaveData())
		{
			SaveData->AddActorSaveData(*It);
		}
	}

	return SaveData;
}

void RestoreWorld(UWorld* World, const ULimenSaveData& SaveData)
{
	const int32 RecordCount = static_cast<int32>(SaveData.GetActorSaveDataCount());

	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* Actor = *It;
		const ILimenSaveObjectInterface* Saveable = Cast<ILimenSaveObjectInterface>(Actor);
		if (!Saveable || !Saveable->ShouldLoadData())
		{
			continue;
		}

		for (int32 Index = 0; Index < RecordCount; ++Index)
		{
			FActorSaveData Record;
			if (SaveData.GetActorSaveData(Index, Record) && Record == Actor)
			{
				// Applies the SaveGame properties and the saved transform.
				if (!Record.LoadData(Actor))
				{
					UE_LOG(LogTemp, Warning, TEXT("Failed to restore %s"), *GetNameSafe(Actor));
				}
				break;
			}
		}
	}
}
```

`ULimenSaveData` returned by `CaptureWorld` is not rooted. Pass it to the save subsystem right away, or store it in a `UPROPERTY`.

To write it to a slot, see [Slot Persistence](limen-save-system-quickstart-slot-persistence.md).

### 4. Save Components and Other Objects

Components and other `UObject`s implement the same interface and are stored as object records. Match them by identifier:

```cpp
#include "Interfaces/LimenSaveObjectInterface.h"
#include "SaveGames/LimenSaveData.h"

void CaptureObject(ULimenSaveData& SaveData, UObject* Object)
{
	const ILimenSaveObjectInterface* Saveable = Cast<ILimenSaveObjectInterface>(Object);
	if (Saveable && Saveable->ShouldSaveData())
	{
		SaveData.AddObjectSaveData(Object);
	}
}

bool RestoreObject(const ULimenSaveData& SaveData, UObject* Object)
{
	const ILimenSaveObjectInterface* Saveable = Cast<ILimenSaveObjectInterface>(Object);
	if (!Saveable || !Saveable->ShouldLoadData())
	{
		return false;
	}

	const FName Id = Saveable->GetUniqueDeterministicId();
	const int32 RecordCount = static_cast<int32>(SaveData.GetObjectSaveDataCount());

	for (int32 Index = 0; Index < RecordCount; ++Index)
	{
		FObjectSaveData Record;
		if (SaveData.GetObjectSaveData(Index, Record) && Record.GetDeterministicId() == Id)
		{
			return Record.LoadData(Object);
		}
	}

	return false;
}
```

`AddObjectSaveData` always appends, and `RestoreObject` uses the first match, so capture each object once into a new `ULimenSaveData`. Identifiers must be unique among object records. For components, include the owner's identifier in it.

## Verification
1. Place a `SaveableDoor` in a level and start play.
2. Set `bIsOpen` to `true`, move the door, and call `CaptureWorld`.
3. Change both values again, then call `RestoreWorld` with the returned data.
4. `bIsOpen` and the transform return to the captured values, `PostDataLoaded()` runs once, and no `Failed to restore` warning is logged.

## Common Pitfalls
- **Missing `SaveGame` specifier.** Properties without it are silently left out.
- **Actor does not move.** `LoadData` applies the saved transform, but a static or missing root component can prevent the move. It still returns `true`.
- **Failed load.** When `LoadData` returns `false` because of an archive error, the target may already be partially changed.
- **Filters are not automatic.** `ShouldSaveData()` and `ShouldLoadData()` have no effect unless your loop calls them.
- **Unmatched records.** Applying a record to the wrong actor is not rejected by `LoadData`. Compare with `Record == Actor` first.
- **Duplicate identifiers.** Two actors with the same identifier share one actor record.
- **Unstable names.** `GetFName()` is a reasonable fallback for actors placed in a level. Actors spawned at runtime need their own `SaveId`, assigned at spawn time.
- **Interface added in Blueprint.** The casts used here and by the module require the interface on a C++ class.

## Next Steps
* [Architecture: Object and Actor Serialization](limen-save-system-system-object-serialization.md)
* [`ULimenSaveData` API Reference](limen-save-system-api-ulimen-save-data.md)
* [Quick Start: Slot Persistence](limen-save-system-quickstart-slot-persistence.md)
