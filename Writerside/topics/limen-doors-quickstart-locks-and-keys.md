# Locks and Keys

## Prerequisites
- **Plugin:** `LimenInteraction` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add these modules to your target's `.Build.cs`. `LimenNotifications` is listed because `Doors/LimenLockDoor.h` includes a notification header, while `LimenDoors` depends on that module only privately:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[]
  {
      "Core",
      "CoreUObject",
      "Engine",
      "LimenCore",
      "LimenInteraction",
      "LimenDoors",
      "LimenNotifications"
  });
  ```
  <!-- TODO: verify that CppClasses/LimenNotification.h belongs to LimenNotifications -->
- **Required Setup:**
  - Two `ULimenInteractableComponent` handles on the door, tagged `in` and `out`.
  - A `ULimenNotificationComponent` on the player's HUD, if you want the unlock messages.
  - A working door setup, as described in [Door State](limen-doors-quickstart-door-state.md).

## Minimal C++ Integration

`ALimenLockDoor` needs a C++ subclass that says which key the player is presenting. Replace `MYGAME_API` with your module's API macro.

### 1. Include the Required Headers

```cpp
#include "Doors/LimenLockDoor.h"
#include "Components/LimenLock.h"
#include "Keys/LimenKey.h"
```

### 2. Core Usage

#### Declare the door

`MyLockDoor.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Doors/LimenLockDoor.h"
#include "MyLockDoor.generated.h"

UCLASS()
class MYGAME_API AMyLockDoor : public ALimenLockDoor
{
    GENERATED_BODY()

public:
    AMyLockDoor(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

protected:
    virtual ALimenKey* GetKeyFromPlayer(ULimenLock* LockContext, AController* InController, APawn* InPawn) const override;
};
```

#### Configure the locks and find the key

This example treats every `ALimenKey` actor attached to the pawn as carried. Replace that search with your inventory query.

`MyLockDoor.cpp`:

```cpp
#include "MyLockDoor.h"

#include "Components/LimenLock.h"
#include "GameFramework/Pawn.h"
#include "Keys/LimenKey.h"

AMyLockDoor::AMyLockDoor(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
    // Locked from outside, free to leave from inside.
    OutsideLock->SetKeyword(TEXT("CellarKey"));
    OutsideLock->SetStartLocked(true);

    // Lets the same key release the outside lock from the inside handle.
    InsideLock->SetKeyword(TEXT("CellarKey"));
}

ALimenKey* AMyLockDoor::GetKeyFromPlayer(ULimenLock* LockContext, AController* InController, APawn* InPawn) const
{
    // LockContext can be an unlocked lock: the inside handle uses the inside
    // keyword to release the outside lock.
    if (LockContext == nullptr || InPawn == nullptr)
    {
        return nullptr;
    }

    TArray<AActor*> AttachedActors;
    InPawn->GetAttachedActors(AttachedActors);

    for (AActor* Actor : AttachedActors)
    {
        ALimenKey* Key = Cast<ALimenKey>(Actor);
        if (Key != nullptr && LockContext->TryKeyword(Key->GetKeyword()))
        {
            return Key;
        }
    }

    return nullptr;
}
```

With this setup, using the inside handle while the outside lock is engaged always moves the door. A player who carries the key also releases the outside lock. A player without it gets the "Door locked" notification and the outside lock stays engaged. Override `InteractInsideHandle` if you want a different rule.

#### Set up the Blueprint

1. Create a Blueprint child of `AMyLockDoor`, for example `BP_CellarDoor`.
2. Add the door visuals and implement the four door events, as described in [Door State](limen-doors-quickstart-door-state.md).
3. Add a `LimenInteractableComponent` at the inside handle and add the component tag `in`.
4. Add a second one at the outside handle and add the component tag `out`.

<!-- TODO: verify any additional ULimenInteractableComponent setup (collision, attachment, prompts) in the LimenInteraction module -->

#### Create the key

1. Create a Blueprint child of `ALimenKey`.
2. Set **Keyword** to `CellarKey`. `FName` comparison is case-insensitive.
3. Make sure picking it up makes it visible to your `GetKeyFromPlayer` search.

#### Using a lock on its own

`ULimenLock` can be added to any actor:

```cpp
// In the header: UPROPERTY(VisibleAnywhere) TObjectPtr<ULimenLock> Lock;

// In the constructor
Lock = CreateDefaultSubobject<ULimenLock>(TEXT("Lock"));
Lock->SetKeyword(TEXT("DrawerKey"));
Lock->SetStartLocked(true);

// When the player uses the drawer with a key
// TryKeyword is needed because ChangeLockedState returns true, without checking
// the keyword, when the lock is already in the requested state.
if (IsValid(Key) && Lock->TryKeyword(Key->GetKeyword())
    && Lock->ChangeLockedState(Controller, Pawn, Key->GetKeyword(), false))
{
    // The lock is now unlocked.
}
```

## Verification

1. Place `BP_CellarDoor` in a level and play.
2. Use the outside handle without the key. The door stays closed and "Door locked" appears.
3. Pick up the key and use the outside handle again. "Door unlocked" appears, and `IsAnyHandleLocked()` returns `false`.
4. Use the handle once more. The door opens.
5. Restart, then use the inside handle. The door opens. With the key, "Door unlocked" appears. Without it, "Door locked" appears.

To check the built-in behavior, run the automation tests under `Limen.Interaction.Doors`.

## Common Pitfalls

* **The door never unlocks.** It is a direct Blueprint child of `ALimenLockDoor`, or a C++ subclass without a `GetKeyFromPlayer` override. The default returns `nullptr`.
* **The inside handle does not release the outside lock.** The key must match the **inside** lock's keyword, and `GetKeyFromPlayer` must return it even though the inside lock is unlocked.
* **Handles do nothing.** The component tags do not match `in` and `out`, or one component carries both tags, in which case only the inside binding is made.
* **Interacting with the door body does nothing.** This is intended. Only the handles work.
* **Unlocking does not open the door.** Unlocking a locked handle and opening it take two interactions.
* **No notification.** The interacting controller is not a player controller, or its HUD has no `ULimenNotificationComponent`.
* **Door opens from code while locked.** `bIgnoreRestrictions` defaults to `true`. Call `OpenDoor(nullptr, nullptr, false)` to respect the locks.
* **A start-open door ignores its locks.** `BeginPlay` opens it with the default flag.
* **Lock never engages.** `bStartLocked` is false, or the component was inactive at `BeginPlay`.

## Next Steps
* [Architecture: Locks and Keys](limen-doors-system-locks-and-keys.md)
* [`ALimenLockDoor` API Reference](limen-doors-api-alimen-lock-door.md)
* [Door State](limen-doors-system-door-state.md)
* [Module Overview](limen-doors-overview.md)
