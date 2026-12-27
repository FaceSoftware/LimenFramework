# HUD Notifications

## Prerequisites

* **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
* **Module Dependency:** Add `LimenNotifications`, along with the engine modules the example uses, to your module's `.Build.cs`:

  ```csharp
  PublicDependencyModuleNames.AddRange(new string[]
  {
      "Core",
      "CoreUObject",
      "Engine",
      "UMG",
      "LimenNotifications"
  });
  ```

  `LimenWidgets`, the module of the widget's base class, is a public dependency of `LimenNotifications`.

* **Required Setup:** A custom `AHUD` class assigned in your Game Mode, and a Widget Blueprint whose parent class is `LimenNotificationWidget`. No Gameplay Tags, Project Settings, or INI entries are needed.

## Minimal C++ Integration

The HUD owns the queue, creates one widget per notification, and removes it when its time is up.

### 1. Include the Required Headers

```cpp
#include "Components/LimenNotificationComponent.h"
#include "CppClasses/LimenNotification.h"
#include "Widgets/LimenNotificationWidget.h"
```

### 2. Core Usage

`MyHUD.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "CppClasses/LimenNotification.h"
#include "MyHUD.generated.h"

class ULimenNotificationComponent;
class ULimenNotificationWidget;

UCLASS()
class AMyHUD : public AHUD
{
    GENERATED_BODY()

public:
    AMyHUD();

    virtual void PostInitializeComponents() override;

    UFUNCTION(BlueprintCallable, Category = "Notifications")
    void Notify(const FText& Title, const FText& Message, float Duration = 3.f);

private:
    UFUNCTION()
    void HandleNewNotification(const FNotificationParams& NotificationParams);

    UPROPERTY(VisibleAnywhere, Category = "Notifications")
    TObjectPtr<ULimenNotificationComponent> NotificationComponent;

    UPROPERTY(EditDefaultsOnly, Category = "Notifications")
    TSubclassOf<ULimenNotificationWidget> NotificationWidgetClass;
};
```

`MyHUD.cpp`:

```cpp
#include "MyHUD.h"

#include "Blueprint/UserWidget.h"
#include "Components/LimenNotificationComponent.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"
#include "Widgets/LimenNotificationWidget.h"

AMyHUD::AMyHUD()
{
    NotificationComponent = CreateDefaultSubobject<ULimenNotificationComponent>(TEXT("NotificationComponent"));
}

void AMyHUD::PostInitializeComponents()
{
    Super::PostInitializeComponents();

    // Bind early so notifications queued before BeginPlay are not missed.
    NotificationComponent->OnNewNotification.AddUniqueDynamic(this, &AMyHUD::HandleNewNotification);
}

void AMyHUD::Notify(const FText& Title, const FText& Message, const float Duration)
{
    FNotificationParams Params;
    Params.bUseCustomDisplayTime = true;
    Params.DisplayTime = Duration;
    Params.NotificationTitle = Title;
    Params.NotificationMessage = Message;

    NotificationComponent->QueueNotification(MakeShared<FLimenNotification>(Params));
}

void AMyHUD::HandleNewNotification(const FNotificationParams& NotificationParams)
{
    APlayerController* PlayerController = GetOwningPlayerController();
    if (!PlayerController || !NotificationWidgetClass)
    {
        return;
    }

    ULimenNotificationWidget* Widget =
        CreateWidget<ULimenNotificationWidget>(PlayerController, NotificationWidgetClass);
    if (!Widget)
    {
        return;
    }

    // The payload holds the requested time, not the one the component chose.
    // 3.0 matches the component's DefaultNotificationDisplayTime.
    const float Duration = NotificationParams.bUseCustomDisplayTime
            && FMath::IsFinite(NotificationParams.DisplayTime) && NotificationParams.DisplayTime > 0.f
        ? NotificationParams.DisplayTime
        : 3.f;

    Widget->AddToViewport();
    Widget->SetNotificationParams(Duration, NotificationParams.NotificationTitle,
                                  NotificationParams.NotificationMessage);

    // The module never removes widgets, so the listener has to.
    FTimerHandle RemoveTimer;
    GetWorldTimerManager().SetTimer(RemoveTimer, FTimerDelegate::CreateWeakLambda(Widget, [Widget]()
    {
        Widget->RemoveFromParent();
    }), Duration, false);
}
```

<!-- TODO: verify that AddToViewport and RemoveFromParent are compatible with ULimenWidget's show/hide and widget-level handling (LimenWidgets module) -->

### 3. Set Up the Widget and HUD

1. Create a Widget Blueprint with `LimenNotificationWidget` as its parent class.
2. Add text blocks for the title and message.
3. Implement the **Notification Params Updated** event and copy its title and message into the text blocks.
4. Create a Blueprint of `AMyHUD` and set **Notification Widget Class** to your widget.
5. Set that Blueprint as the **HUD Class** in your Game Mode.

### 4. Send a Notification

Call this from code that runs on the owning client:

```cpp
#include "GameFramework/PlayerController.h"
#include "MyHUD.h"

void ShowItemPickedUp(const APlayerController* PlayerController)
{
    if (AMyHUD* Hud = PlayerController ? PlayerController->GetHUD<AMyHUD>() : nullptr)
    {
        Hud->Notify(
            NSLOCTEXT("Notifications", "ItemTitle", "Item acquired"),
            NSLOCTEXT("Notifications", "ItemMessage", "You picked up a key."),
            4.f);
    }
}
```

## Verification

1. Play in editor and call `ShowItemPickedUp`. The widget appears with the title and message, then disappears after four seconds.
2. Check the Output Log for `LogLimenCore` with `Queued new notification. Total queued (including this one): 1`.
3. Call it twice in quick succession. The second call logs `Ignoring duplicated notification` and creates no widget.
4. To test the module itself, run the `Limen.Core.Notifications` automation tests.

## Common Pitfalls

* **Component on the wrong actor.** It must be owned by an `AHUD`. Any other owner fails a `checkf` on the first `QueueNotification`.
* **Overlapping widgets.** Up to six notifications are active at once, and `AddToViewport` alone does not stack them. Add the widgets to a container such as a vertical box, or set **Max Consecutive Notifications** to `1` on the component.
* **Widget never disappears.** Neither the component nor the widget removes it, and there is no expiry delegate.
* **Repeated message ignored.** Duplicates are matched by title and message, ignoring case, even across separate instances. A different display time does not make it unique.
* **Widget and queue out of sync.** Set `bUseCustomDisplayTime` to `true` so both use the same duration. If you change `DefaultNotificationDisplayTime`, update the fallback in your listener too.
* **Calling from Blueprint.** `QueueNotification` and `SetNotificationParams` are C++ only. The `Notify` wrapper above exposes queueing to Blueprint.
* **Calling on the server.** A HUD exists only for the local player. Use a client RPC to reach a remote player.
* **Calling before the HUD exists.** `ShowItemPickedUp` does nothing if the controller has no `AMyHUD` yet. Nothing is stored for later.
* **Paused game.** Both the component and the listener use world timers, so notifications do not expire while the game is paused.
* **Negative delay.** `GetDelayTime` returns a negative value when the show and hide animations are longer than the display time. Check `bIsPositive` before using the result as a delay.

## Next Steps

* [Architecture: HUD Notifications](limen-notifications-system-hud-notifications.md)
* [`ULimenNotificationComponent` API Reference](limen-notifications-api-ulimen-notification-component.md)
* [Module Overview](limen-notifications-overview.md)
