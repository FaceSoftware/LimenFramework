# Tool Activation

## Prerequisites
- **Plugin:** `LimenInteraction` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"LimenTools"` to your `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "LimenTools" });
  ```
  For the optional save and restore step, also add `"LimenSaveSystem"`.

## Minimal C++ Integration

This example creates a scanner tool and an actor that owns and toggles it. Replace `MYGAME_API` with your module's export macro.

### 1. Include the Required Headers
```cpp
#include "Actors/LimenTool.h"
```

### 2. Core Usage

`ScannerTool.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Actors/LimenTool.h"
#include "ScannerTool.generated.h"

class USceneComponent;

UCLASS()
class MYGAME_API AScannerTool : public ALimenTool
{
	GENERATED_BODY()

public:
	AScannerTool();

	virtual bool CanActivate() const override;

	/** Powers the scanner up or down. */
	void SetHasPower(bool bInHasPower);

protected:
	virtual void ToolActivated() override;
	virtual void ToolDeactivated() override;

private:
	bool bHasPower = true;
};
```

`ScannerTool.cpp`:

```cpp
#include "ScannerTool.h"

#include "Components/SceneComponent.h"

AScannerTool::AScannerTool()
{
	// ALimenTool creates no scene component.
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

bool AScannerTool::CanActivate() const
{
	return Super::CanActivate() && bHasPower;
}

void AScannerTool::SetHasPower(bool bInHasPower)
{
	bHasPower = bInHasPower;

	// CanActivate() is not polled, so turn the tool off explicitly.
	if (!bHasPower)
	{
		DeactivateTool();
	}
}

void AScannerTool::ToolActivated()
{
	Super::ToolActivated();
	UE_LOG(LogTemp, Log, TEXT("Scanner on"));
}

void AScannerTool::ToolDeactivated()
{
	Super::ToolDeactivated();
	UE_LOG(LogTemp, Log, TEXT("Scanner off"));
}
```

`ScannerUser.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ScannerUser.generated.h"

class AScannerTool;

UCLASS()
class MYGAME_API AScannerUser : public AActor
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;

	/** Call this from your input handling. */
	void UseScanner();

private:
	UPROPERTY()
	TObjectPtr<AScannerTool> Scanner;

	UFUNCTION()
	void HandleScannerStateChanged(const bool bIsActive);
};
```

`ScannerUser.cpp`:

```cpp
#include "ScannerUser.h"

#include "Engine/World.h"
#include "ScannerTool.h"

void AScannerUser::BeginPlay()
{
	Super::BeginPlay();

	Scanner = GetWorld()->SpawnActor<AScannerTool>();
	if (Scanner)
	{
		Scanner->OnToolActiveStateChanged.AddDynamic(this, &ThisClass::HandleScannerStateChanged);
	}
}

void AScannerUser::UseScanner()
{
	if (Scanner)
	{
		Scanner->ToggleTool();
	}
}

void AScannerUser::HandleScannerStateChanged(const bool bIsActive)
{
	UE_LOG(LogTemp, Log, TEXT("Scanner state: %s"), bIsActive ? TEXT("active") : TEXT("inactive"));
}
```

### 3. Save and Restore (Optional)

The active state is part of the tool's SaveGame data. Capture a record while the tool is in play, and apply it to a tool that has already begun play. The hooks and the delegate then run without extra code.

```cpp
#include "SaveGames/LimenSaveData.h"
#include "ScannerTool.h"

// Capture while the tool is in play: ending play deactivates it.
FActorSaveData Record(Scanner);

// Later, on a tool that has begun play.
if (Record.LoadData(Scanner))
{
	// A restore does not call CanActivate(). Apply the power rule again here;
	// SetHasPower(false) turns a restored scanner off.
}
```

## Verification

Place an `AScannerUser` in a level and play. The log shows `Scanner off` once, from `BeginPlay`. Calling `UseScanner()` logs `Scanner on` followed by `Scanner state: active`; calling it again logs `Scanner off` followed by `Scanner state: inactive`.

## Common Pitfalls

* **Hooks running twice.** `BeginPlay` and SaveGame restores can call a hook without a change of state. Do not count transitions or spawn one-off effects there; use `OnToolActiveStateChanged` for that.
* **Loading before `BeginPlay`.** The saved state is applied without a broadcast, so read `IsActive()` afterwards. With `bStartActive` set, a saved "off" state is lost and the tool turns on. Apply saved data once the tool has begun play.
* **Restoring past `CanActivate()`.** A restored active tool stays on even if your condition now fails.
* **Saving too late.** `EndPlay` deactivates the tool, so a record captured afterwards is inactive.
* **Dropping `Super::CanActivate()`.** An active tool could then be activated again and broadcast `true` twice.
* **Missing a start-active broadcast.** With `bStartActive` set, the broadcast happens during the tool's `BeginPlay`. A binding added after `SpawnActor` returns in a running world is too late; read `IsActive()` for the initial state.
* **Calling from Blueprint.** `ActivateTool`, `DeactivateTool`, `ToggleTool`, and `IsActive` are C++ only. Add `UFUNCTION(BlueprintCallable)` wrappers under new names in your subclass.
* **Multiplayer.** The state is not replicated.

## Next Steps
* [Architecture: Tool Activation](limen-tools-system-tool-activation.md)
* [Flashlight](limen-tools-quickstart-flashlight.md)
* [Module Overview](limen-tools-overview.md)
