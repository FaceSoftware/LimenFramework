# Battery

## Prerequisites
- **Plugin:** `LimenInteraction` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"LimenTools"` to your `.Build.cs`. Add `"LimenAbilitySystem"` to call functions of the capacity attribute, and `"LimenSaveSystem"` to capture save records:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "LimenAbilitySystem", "LimenSaveSystem", "LimenTools" });
  ```

## Minimal C++ Integration

The module does not connect batteries to tools. This example does: a flashlight that only works with a charged battery and drains it while on. Replace `MYGAME_API` with your module's export macro.

### 1. Include the Required Headers
```cpp
#include "Actors/LimenBattery.h"
#include "Actors/LimenFlashlight.h"
```

### 2. Core Usage

`BatteryFlashlight.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Actors/LimenFlashlight.h"
#include "BatteryFlashlight.generated.h"

class ALimenBattery;

UCLASS()
class MYGAME_API ABatteryFlashlight : public ALimenFlashlight
{
	GENERATED_BODY()

public:
	virtual void Tick(float DeltaSeconds) override;
	virtual bool CanActivate() const override;

	/** Replaces the battery. Pass nullptr to remove it. */
	void InsertBattery(ALimenBattery* NewBattery);

private:
	/** Charge units consumed per second while the light is on. */
	UPROPERTY(EditDefaultsOnly)
	float DrainPerSecond = 5.f;

	UPROPERTY()
	TObjectPtr<ALimenBattery> Battery;
};
```

`BatteryFlashlight.cpp`:

```cpp
#include "BatteryFlashlight.h"

#include "Actors/LimenBattery.h"

void ABatteryFlashlight::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!IsActive())
	{
		return;
	}

	if (Battery)
	{
		Battery->Drain(DrainPerSecond * DeltaSeconds);
	}

	// Also covers a restored save, which turns the tool on without calling CanActivate().
	if (!Battery || Battery->IsEmpty())
	{
		UE_LOG(LogTemp, Log, TEXT("No charge"));
		DeactivateTool();
	}
}

bool ABatteryFlashlight::CanActivate() const
{
	return Super::CanActivate() && Battery && !Battery->IsEmpty();
}

void ABatteryFlashlight::InsertBattery(ALimenBattery* NewBattery)
{
	Battery = NewBattery;

	if (!Battery || Battery->IsEmpty())
	{
		DeactivateTool();
	}
}
```

Use it from any actor:

```cpp
#include "Actors/LimenBattery.h"
#include "BatteryFlashlight.h"
#include "Engine/World.h"

// Inside an AActor member function, after BeginPlay.
ABatteryFlashlight* Flashlight = GetWorld()->SpawnActor<ABatteryFlashlight>();
ALimenBattery* Battery = GetWorld()->SpawnActor<ALimenBattery>();
if (Flashlight && Battery)
{
	Flashlight->InsertBattery(Battery);
	Flashlight->ToggleTool();
}
```

### 3. Change the Capacity (Optional)

Set both the initial value and the maximum in a subclass constructor. A native battery has no scene component, so add one to place it in a level. This step also needs `#include "Attributes/LimenBatteryAttribute.h"`, as shown.

<!-- TODO: verify SetMaxValue() and SetInitialValue(); they are declared in LimenAbilitySystem, outside this module -->

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Actors/LimenBattery.h"
#include "Attributes/LimenBatteryAttribute.h"
#include "Components/StaticMeshComponent.h"
#include "LargeBattery.generated.h"

UCLASS()
class MYGAME_API ALargeBattery : public ALimenBattery
{
	GENERATED_BODY()

public:
	ALargeBattery()
	{
		RootComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
		GetBatteryCapacity()->SetMaxValue(200.f);
		GetBatteryCapacity()->SetInitialValue(200.f);
	}
};
```

### 4. Save and Restore the Charge (Optional)

The charge is part of the battery's SaveGame data, including an empty one.

```cpp
#include "Actors/LimenBattery.h"
#include "Engine/World.h"
#include "SaveGames/LimenSaveData.h"

// Inside an AActor member function. Capture.
FActorSaveData Record(Battery);

// Apply to a new battery.
ALimenBattery* Restored = GetWorld()->SpawnActor<ALimenBattery>();
if (Restored && Record.LoadData(Restored))
{
	// Restored->GetPercentage() now matches Battery->GetPercentage().
}
```

The flashlight in this example does not save which battery it holds. Call `InsertBattery()` again after loading, before the next tick turns an active flashlight off.

## Verification

Run the usage snippet. With the default values the light stays on for about 20 seconds, then `No charge` is logged and the light turns off. `Battery->GetPercentage()` returns `0`, and `Flashlight->ToggleTool()` now returns `false`.

## Common Pitfalls

* **Battery reads as empty right after a deferred spawn.** The charge is set in `OnConstruction`. With `SpawnActorDeferred`, call `FinishSpawning` before reading it. A record can be loaded before `FinishSpawning`; the restored charge is kept.
* **Changing only the maximum.** The battery still starts at `100` units.
* **Units.** `Drain()` takes charge units, not a percentage.
* **Changed capacity after loading.** Only the current charge is saved, in charge units. Restore it onto a battery class with the same maximum.
* **Recharging unexpectedly being off.** The default rate is `-1`. Set a positive rate to enable it.
* **Lifetime.** Hold batteries in a `UPROPERTY`, and remember that destroying the battery actor destroys its charge.
* **Multiplayer.** Neither the charge nor the tool state in this example is replicated.

## Next Steps
* [Architecture: Battery](limen-tools-system-battery.md)
* [`ULimenAttributeBase` API Reference](limen-ability-system-api-ulimen-attribute-base.md)
* [Module Overview](limen-tools-overview.md)
