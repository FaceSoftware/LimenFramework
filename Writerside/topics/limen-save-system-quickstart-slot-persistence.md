# Slot Persistence

## Prerequisites
- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"LimenSaveSystem"` to `PublicDependencyModuleNames` (or `PrivateDependencyModuleNames`) in your target's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "LimenSaveSystem" });
  ```

## Minimal C++ Integration

The example saves and loads a small profile. Replace `MYGAME_API` with your module's API macro.

### 1. Include the Required Headers
```cpp
#include "SaveGames/LimenSaveData.h"
#include "Subsystems/LimenSaveSubsystem.h"
```

### 2. Define the Save Data

`MyProfileSaveData.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "SaveGames/LimenSaveData.h"
#include "MyProfileSaveData.generated.h"

UCLASS()
class MYGAME_API UMyProfileSaveData : public ULimenSaveData
{
	GENERATED_BODY()

public:
	UPROPERTY()
	int32 Score = 0;
};
```

### 3. Core Usage

`ProfileSaver.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Subsystems/LimenSaveSubsystem.h"
#include "ProfileSaver.generated.h"

class UMyProfileSaveData;

UCLASS()
class MYGAME_API AProfileSaver : public AActor
{
	GENERATED_BODY()

public:
	bool SaveProfile(int32 Score);
	bool LoadProfile();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleSaveStateChanged(const ESaveState CurrentSaveState);

	UPROPERTY()
	TObjectPtr<UMyProfileSaveData> ProfileData;
};
```

`ProfileSaver.cpp`:

```cpp
#include "ProfileSaver.h"

#include "MyProfileSaveData.h"

void AProfileSaver::BeginPlay()
{
	Super::BeginPlay();

	if (ULimenSaveSubsystem* SaveSubsystem = ULimenSaveSubsystem::Get(GetWorld()))
	{
		SaveSubsystem->OnSaveStateChanged.AddDynamic(this, &AProfileSaver::HandleSaveStateChanged);
	}
}

void AProfileSaver::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (ULimenSaveSubsystem* SaveSubsystem = ULimenSaveSubsystem::Get(GetWorld()))
	{
		SaveSubsystem->OnSaveStateChanged.RemoveDynamic(this, &AProfileSaver::HandleSaveStateChanged);
	}

	Super::EndPlay(EndPlayReason);
}

bool AProfileSaver::SaveProfile(const int32 Score)
{
	ULimenSaveSubsystem* SaveSubsystem = ULimenSaveSubsystem::Get(GetWorld());
	if (!SaveSubsystem)
	{
		return false;
	}

	UMyProfileSaveData* Data = NewObject<UMyProfileSaveData>(this);
	Data->Score = Score;

	return SaveSubsystem->SaveDataAsync(Data, TEXT("Profile"),
		[](const FString& SlotName, const int32 UserIndex, const bool bSuccess)
		{
			UE_LOG(LogTemp, Log, TEXT("Saved slot %s: %d"), *SlotName, bSuccess);
		});
}

bool AProfileSaver::LoadProfile()
{
	ULimenSaveSubsystem* SaveSubsystem = ULimenSaveSubsystem::Get(GetWorld());
	if (!SaveSubsystem)
	{
		return false;
	}

	TWeakObjectPtr<AProfileSaver> WeakThis(this);

	return SaveSubsystem->LoadDataAsync(TEXT("Profile"),
		[WeakThis](const FString& SlotName, const int32 UserIndex, ULimenSaveData* LoadedData)
		{
			if (AProfileSaver* Saver = WeakThis.Get())
			{
				Saver->ProfileData = Cast<UMyProfileSaveData>(LoadedData);
				UE_LOG(LogTemp, Log, TEXT("Loaded slot %s: %s"), *SlotName, *GetNameSafe(LoadedData));
			}
		});
}

void AProfileSaver::HandleSaveStateChanged(const ESaveState CurrentSaveState)
{
	UE_LOG(LogTemp, Log, TEXT("Save state: %s"), *UEnum::GetValueAsString(CurrentSaveState));
}
```

### Synchronous Alternative

```cpp
// Inside an AProfileSaver member function.
if (ULimenSaveSubsystem* SaveSubsystem = ULimenSaveSubsystem::Get(GetWorld()))
{
	UMyProfileSaveData* Data = NewObject<UMyProfileSaveData>(this);
	Data->Score = 100;

	if (SaveSubsystem->SaveData(Data, TEXT("Profile")))
	{
		ProfileData = SaveSubsystem->LoadData<UMyProfileSaveData>(TEXT("Profile"));
	}
}
```

Synchronous calls block the game thread and do not broadcast `OnSaveStateChanged`.

## Verification
1. Call `SaveProfile(100)`. It returns `true`, and the log shows `Saving`, then `SavingComplete`, then the callback message.
2. On desktop platforms, `Profile.sav` appears in your project's `Saved/SaveGames` folder.
3. After that message, call `LoadProfile()`. The log shows `Loading` and `LoadingComplete`, and `ProfileData->Score` is `100`.

## Common Pitfalls
- **Load right after save.** While the save is running, `LoadDataAsync` returns `false`. Start the load from the save callback.
- **Callback never runs.** A rejected request returns `false` and does not call the callback.
- **Template save overwrites with defaults.** `SaveData<UMyProfileSaveData>(TEXT("Profile"))` writes a new, empty instance.
- **Data collected too soon.** Keep the loaded object in a `UPROPERTY`.
- **Wrong world.** `ULimenSaveSubsystem::Get` returns `nullptr` for a null world or a world without a game instance, such as an editor world. Check the result.
- **Slot name casing.** Use the same casing for saving and loading, since `LoadDataAsync` takes an `FName`.

## Next Steps
* [Architecture: Slot Persistence](limen-save-system-system-slot-persistence.md)
* [`ULimenSaveSubsystem` API Reference](limen-save-system-api-ulimen-save-subsystem.md)
* [Quick Start: Object and Actor Serialization](limen-save-system-quickstart-object-serialization.md)
* [Quick Start: Save Indicator](limen-save-system-quickstart-save-indicator.md)
