# Notification Triggers

## Prerequisites

* **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
* **Module Dependency:** Add these modules to your module's `.Build.cs`:

  ```csharp
  PublicDependencyModuleNames.AddRange(new string[]
  {
      "Core",
      "CoreUObject",
      "Engine",
      "LimenCore",
      "LimenNotifications",
      "LimenTriggers"
  });
  ```

  The example code uses `Engine` and `LimenNotifications` types directly, and the optional trigger subclass inherits from a `LimenCore` class, so list those modules alongside `LimenTriggers`.

* **Required Setup:** A HUD with a `ULimenNotificationComponent`, assigned as the HUD class of your Game Mode. No Gameplay Tags, Project Settings, or INI entries are needed.

## Minimal C++ Integration

<!-- TODO: verify NotificationTitle, NotificationMessage, bUseCustomDisplayTime and the OnNewNotification DisplayTime behavior (LimenNotifications source, outside this module) -->

The example creates a HUD that receives notifications and writes them to the log. To show them on screen, replace the log line with a widget as described in [HUD Notifications](limen-notifications-quickstart-hud-notifications.md).

### 1. Include the Required Headers

```cpp
#include "Components/LimenNotificationComponent.h"
#include "CppClasses/LimenNotification.h"
#include "Triggers/LimenNotificationTrigger.h"
```

### 2. Core Usage

`MyNotificationHUD.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "CppClasses/LimenNotification.h"
#include "MyNotificationHUD.generated.h"

class ULimenNotificationComponent;

UCLASS()
class AMyNotificationHUD : public AHUD
{
    GENERATED_BODY()

public:
    AMyNotificationHUD();

    virtual void PostInitializeComponents() override;

private:
    UFUNCTION()
    void HandleNewNotification(const FNotificationParams& NotificationParams);

    UPROPERTY(VisibleAnywhere, Category = "Notifications")
    TObjectPtr<ULimenNotificationComponent> NotificationComponent;
};
```

`MyNotificationHUD.cpp`:

```cpp
#include "MyNotificationHUD.h"

#include "Components/LimenNotificationComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogMyNotificationHUD, Log, All);

AMyNotificationHUD::AMyNotificationHUD()
{
    NotificationComponent = CreateDefaultSubobject<ULimenNotificationComponent>(TEXT("NotificationComponent"));
}

void AMyNotificationHUD::PostInitializeComponents()
{
    Super::PostInitializeComponents();
    NotificationComponent->OnNewNotification.AddUniqueDynamic(this, &ThisClass::HandleNewNotification);
}

void AMyNotificationHUD::HandleNewNotification(const FNotificationParams& NotificationParams)
{
    UE_LOG(LogMyNotificationHUD, Log, TEXT("%s: %s"),
           *NotificationParams.NotificationTitle.ToString(),
           *NotificationParams.NotificationMessage.ToString());
}
```

`MyGameMode.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "MyGameMode.generated.h"

UCLASS()
class AMyGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    AMyGameMode();
};
```

`MyGameMode.cpp`:

```cpp
#include "MyGameMode.h"

#include "MyNotificationHUD.h"

AMyGameMode::AMyGameMode()
{
    HUDClass = AMyNotificationHUD::StaticClass();
}
```

### 3. Place and Configure the Trigger

1. Make `AMyGameMode` (or a Blueprint of it) the active Game Mode for the level.
2. Drag a `LimenNotificationTrigger` into the level and scale it to fit the area.
3. In the Details panel, under **Limen > Notifications**, set the **Notification Title** and **Notification Message**.
4. For a custom duration, enable **Use Custom Display Time** and set **Display Time** above zero.

### Optional: A Larger Default Volume

To avoid scaling every instance, subclass the trigger. The notification text is still set in the editor, because the property is private.

`MyAreaNotificationTrigger.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Triggers/LimenNotificationTrigger.h"
#include "MyAreaNotificationTrigger.generated.h"

UCLASS()
class AMyAreaNotificationTrigger : public ALimenNotificationTrigger
{
    GENERATED_BODY()

public:
    AMyAreaNotificationTrigger();
};
```

`MyAreaNotificationTrigger.cpp`:

```cpp
#include "MyAreaNotificationTrigger.h"

#include "Components/BoxComponent.h"

AMyAreaNotificationTrigger::AMyAreaNotificationTrigger()
{
    GetCollisionComponent()->InitBoxExtent(FVector(300.f, 300.f, 150.f));
}
```

## Verification

1. Play in editor and walk into the volume.
2. The Output Log shows your title and message under `LogMyNotificationHUD`.
3. It also shows `Triggered: OnBeginOverlap` under `LogLimenCore`. This line appears only when the trigger reached the notification component.

## Common Pitfalls

* **No log and no message.** The entering actor is not a player-controlled pawn, the HUD class is not set, or the HUD has no `ULimenNotificationComponent`. All of these fail silently.
* **Component on the wrong actor.** The trigger searches only the HUD. A notification component on the pawn or player controller is not found.
* **Empty message.** The title and message are empty until you fill them in.
* **Custom duration ignored.** Setting **Display Time** alone does nothing; **Use Custom Display Time** must also be enabled.
* **Widget disappears at once.** The listener receives `DisplayTime = 0` from an unmodified trigger. Use your own fallback when the value is not positive or the custom flag is off.
* **Forgot `Super` in an override.** Without `Super::ComponentBeginOverlap`, no notification is queued.
* **Testing as dedicated server or with other players.** Each message appears only on the machine of the player who entered. Make sure the trigger overlaps on that client.

## Next Steps

* [Architecture: Notification Triggers](limen-triggers-system-notification-triggers.md)
* [`ALimenNotificationTrigger` API Reference](limen-triggers-api-a-limen-notification-trigger.md)
* [HUD Notifications Quick Start](limen-notifications-quickstart-hud-notifications.md)
* [Module Overview](limen-triggers-overview.md)
