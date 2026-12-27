# Hint Lifecycle

## Prerequisites

- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** add these modules to your `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[]
  {
      "Core", "CoreUObject", "Engine", "UMG",
      "LimenHints", "LimenWidgets"
  });
  ```
- **Required Setup:** a Widget Blueprint, here called `WBP_Hint`:
    1. Set its parent class to `LimenHintWidget`.
    2. Add two Text Blocks.
    3. Bind one to the `Title` variable and the other to the `Text` variable.

## Minimal C++ Integration

This example defines a hint and lets a player controller own it.

### 1. Include the Required Headers

```cpp
#include "Objects/LimenHint.h"
#include "UMG/LimenHintWidget.h"
```

### 2. Define the Hint

```cpp
// MyJumpHint.h
#pragma once

#include "CoreMinimal.h"
#include "Objects/LimenHint.h"
#include "MyJumpHint.generated.h"

UCLASS()
class UMyJumpHint : public ULimenHint
{
    GENERATED_BODY()

public:
    // HideHint is protected, so expose a way to dismiss the hint for good.
    void Dismiss() { HideHint(); }

protected:
    virtual void SetHintText(FText& OutTitle, FText& OutBody) override;
    virtual void PreSetup() override;
};
```

```cpp
// MyJumpHint.cpp
#include "MyJumpHint.h"

#include "Blueprint/UserWidget.h"
#include "UMG/LimenHintWidget.h"

void UMyJumpHint::SetHintText(FText& OutTitle, FText& OutBody)
{
    OutTitle = NSLOCTEXT("MyHints", "JumpTitle", "Jumping");
    OutBody = NSLOCTEXT("MyHints", "JumpBody", "Press Space to jump.");
}

void UMyJumpHint::PreSetup()
{
    ULimenHintWidget* Widget = GetHintWidget();
    if (Widget && !Widget->IsInViewport())
    {
        Widget->SetVisibility(ESlateVisibility::Collapsed);
        Widget->AddToViewport();
    }
}
```

<!-- TODO: verify whether ULimenWidget::ShowWidget already adds the widget to the viewport; if it does, the PreSetup override is unnecessary -->

### 3. Core Usage

```cpp
// MyPlayerController.h
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "MyPlayerController.generated.h"

class ULimenHintWidget;
class UMyJumpHint;

UCLASS()
class AMyPlayerController : public APlayerController
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable)
    void DismissJumpHint();

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    // Assign WBP_Hint in a Blueprint subclass of this controller.
    UPROPERTY(EditDefaultsOnly)
    TSubclassOf<ULimenHintWidget> HintWidgetClass;

private:
    void HandleJumpHintDismissed();

    UPROPERTY()
    TObjectPtr<UMyJumpHint> JumpHint;
};
```

```cpp
// MyPlayerController.cpp
#include "MyPlayerController.h"

#include "MyJumpHint.h"
#include "UMG/LimenHintWidget.h"

void AMyPlayerController::BeginPlay()
{
    Super::BeginPlay();

    if (!IsLocalController() || !HintWidgetClass) { return; }

    // The outer gives the hint its world.
    JumpHint = NewObject<UMyJumpHint>(this);
    JumpHint->OnHintDismissed.AddUObject(this, &AMyPlayerController::HandleJumpHintDismissed);
    JumpHint->SetHintWidgetClass(HintWidgetClass);
    JumpHint->Initialize();
    JumpHint->Enable();
}

void AMyPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    // The hint does not remove its widget when its owner goes away.
    if (JumpHint)
    {
        JumpHint->ReleaseWidget();
    }

    Super::EndPlay(EndPlayReason);
}

void AMyPlayerController::DismissJumpHint()
{
    if (JumpHint)
    {
        JumpHint->Dismiss();
    }
}

void AMyPlayerController::HandleJumpHintDismissed()
{
    UE_LOG(LogTemp, Log, TEXT("Jump hint dismissed"));
}
```

## Verification

1. Play with a game mode that uses a Blueprint subclass of `AMyPlayerController`.
2. The hint appears with the title `Jumping`.
3. Call `DismissJumpHint` from Blueprint. The widget is removed and `Jump hint dismissed` is logged once.
4. `JumpHint->GetHintWidget()` now returns `nullptr`, and `HasEverBeenVisible()` returns `true`.

## Common Pitfalls

* **Nothing appears:** the widget class is unset, there was no player controller at `Initialize()`, or the widget is not in the viewport. None of these logs a message from the module.
* **Widget left on screen:** call `ReleaseWidget()` when the owner of your hint leaves play. It does not broadcast `OnHintDismissed`.
* **Calling `Enable()` before `Initialize()`:** the automatic show is used up, and initializing afterwards shows nothing.
* **Re-enabling does not reshow:** `Disable()` followed by `Enable()` leaves the hint hidden.
* **No automatic dismissal:** the hint stays until `Disable()` or `HideHint()` is called.
* **Losing the hint to garbage collection:** store it in a `UPROPERTY` or a `TStrongObjectPtr`.

## Next Steps

* [Architecture: Hint Lifecycle](limen-hints-system-hint-lifecycle.md)
* [`ULimenHint` API Reference](limen-hints-api-u-limen-hint.md)
* [Hint Manager Quick Start](limen-hints-quickstart-hint-manager.md)
* [Module Overview](limen-hints-overview.md)
