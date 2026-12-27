# Hint Manager

## Prerequisites

- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** add these modules to your `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[]
  {
      "Core", "CoreUObject", "Engine", "UMG",
      "LimenCore", "LimenHints", "LimenWidgets"
  });
  ```
- **Required Setup:**
    * `UMyJumpHint` and `WBP_Hint` from the [Hint Lifecycle Quick Start](limen-hints-quickstart-hint-lifecycle.md).
    * A Blueprint subclass of `LimenHintsManager`, here `BP_HintsManager`, with:
        * **Hint Widget Class** set to `WBP_Hint` in class defaults;
        * `MyJumpHint` added to **Hint Classes**.
    * One `BP_HintsManager` placed in the level.

## Minimal C++ Integration

A player controller initializes the placed manager, listens for a hint being dismissed or switched off, and enables hints. Use this controller instead of the one in the lifecycle example, so the hint is not created twice.

### 1. Include the Required Headers

```cpp
#include "GameplayManagers/LimenHintsManager.h"
#include "Objects/LimenHint.h"
```

`LimenHintsManager.h` only forward-declares `ULimenHint`, so include `Objects/LimenHint.h` before calling `GetHint`.

### 2. Core Usage

```cpp
// MyHintPlayerController.h
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "MyHintPlayerController.generated.h"

class ALimenHintsManager;

UCLASS()
class AMyHintPlayerController : public APlayerController
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable)
    void DismissJumpHint();

    UFUNCTION(BlueprintCallable)
    void SetHintsAllowed(bool bAllowed);

protected:
    virtual void BeginPlay() override;

private:
    void HandleJumpHintDismissed();

    TWeakObjectPtr<ALimenHintsManager> HintsManager;
};
```

```cpp
// MyHintPlayerController.cpp
#include "MyHintPlayerController.h"

#include "GameplayManagers/LimenHintsManager.h"
#include "Kismet/GameplayStatics.h"
#include "MyJumpHint.h"
#include "Objects/LimenHint.h"

void AMyHintPlayerController::BeginPlay()
{
    Super::BeginPlay();

    if (!IsLocalController()) { return; }

    HintsManager = Cast<ALimenHintsManager>(
        UGameplayStatics::GetActorOfClass(this, ALimenHintsManager::StaticClass()));
    if (!HintsManager.IsValid()) { return; }

    // InitializeHints must run only once per manager.
    if (!HintsManager->GetHint<ULimenHint>())
    {
        HintsManager->InitializeHints();
    }

    if (UMyJumpHint* Hint = HintsManager->GetHint<UMyJumpHint>())
    {
        Hint->OnHintDismissed.AddUObject(this, &AMyHintPlayerController::HandleJumpHintDismissed);
    }

    HintsManager->EnableHints();
}

void AMyHintPlayerController::DismissJumpHint()
{
    if (!HintsManager.IsValid()) { return; }

    if (UMyJumpHint* Hint = HintsManager->GetHint<UMyJumpHint>())
    {
        Hint->Dismiss();
    }
}

void AMyHintPlayerController::SetHintsAllowed(const bool bAllowed)
{
    if (!HintsManager.IsValid()) { return; }

    bAllowed ? HintsManager->EnableHints() : HintsManager->DisableHints();
}

void AMyHintPlayerController::HandleJumpHintDismissed()
{
    if (!HintsManager.IsValid()) { return; }

    const UMyJumpHint* Hint = HintsManager->GetHint<UMyJumpHint>();
    if (!Hint) { return; }

    // HideHint releases the widget before it broadcasts. Disable keeps it.
    if (Hint->GetHintWidget())
    {
        UE_LOG(LogTemp, Log, TEXT("Jump hint switched off"));
    }
    else
    {
        UE_LOG(LogTemp, Log, TEXT("Jump hint dismissed"));
    }
}
```

## Verification

1. Play with a game mode that uses `AMyHintPlayerController`.
2. The jump hint appears, and `AreHintsEnabled()` returns `true`.
3. Call `SetHintsAllowed(false)`. The hint hides and `Jump hint switched off` is logged.
4. Call `SetHintsAllowed(true)`. The hint does **not** reappear. This is expected.
5. Restart, and call `DismissJumpHint` while the hint is visible. The widget is removed and `Jump hint dismissed` is logged.

## Common Pitfalls

* **No hints at all:** `InitializeHints()` was never called. The manager does not call it itself.
* **Manager not found:** no manager is placed in the level. Place exactly one.
* **Assertion during initialization:** `HintClasses` has an empty, unloadable, or abstract entry, or no widget class is set.
* **Duplicate hints:** `InitializeHints()` was called twice.
* **All hints on screen at once:** `EnableHints()` shows every hint that has not attempted to show yet. See [Runtime Execution](limen-hints-system-hint-manager.md) for how to defer one.
* **Another system already initializes the manager:** if you use [`ALimenSaveableHintsManager`](limen-game-saves-system-saveable-hints.md), do not add your own `InitializeHints()` call.

## Next Steps

* [Architecture: Hint Manager](limen-hints-system-hint-manager.md)
* [`ALimenHintsManager` API Reference](limen-hints-api-a-limen-hints-manager.md)
* [Hint Triggers Quick Start](limen-hints-quickstart-hint-triggers.md)
* [Module Overview](limen-hints-overview.md)
