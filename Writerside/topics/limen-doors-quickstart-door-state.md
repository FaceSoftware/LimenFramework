# Door State

## Prerequisites
- **Plugin:** `LimenInteraction` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"LimenDoors"` and the modules it builds on to your target's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[]
  {
      "Core",
      "CoreUObject",
      "Engine",
      "LimenCore",
      "LimenInteraction",
      "LimenDoors"
  });
  ```
- **Required Setup:** None. No Gameplay Tags, Project Settings, or INI entries are read by the door base class.

## Minimal C++ Integration

`ALimenDoorBase` is abstract, so you must subclass it. This example moves a mesh from C++ and uses a timer as a stand-in for an animation. Replace `MYGAME_API` with your module's API macro.

<tip>
<p>If you animate in Blueprint, you do not need the C++ subclass below. See <b>Blueprint alternative</b>.</p>
</tip>

### 1. Include the Required Headers

```cpp
#include "Doors/LimenDoorBase.h"
```

### 2. Core Usage

#### Declare the door

`MyTimedDoor.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Doors/LimenDoorBase.h"
#include "MyTimedDoor.generated.h"

class UStaticMeshComponent;

UCLASS()
class MYGAME_API AMyTimedDoor : public ALimenDoorBase
{
    GENERATED_BODY()

public:
    AMyTimedDoor(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

    virtual void OpenDoor(AController* InController = nullptr, APawn* InPawn = nullptr, const bool bIgnoreRestrictions = true) override;
    virtual void CloseDoor(AController* InController = nullptr, APawn* InPawn = nullptr) override;
    virtual void OpenDoorWithoutAnimation(AController* InController = nullptr, APawn* InPawn = nullptr, const bool bIgnoreRestrictions = true) override;
    virtual void CloseDoorWithoutAnimation(AController* InController = nullptr, APawn* InPawn = nullptr) override;

private:
    void ApplyPose(bool bOpen);
    void StartTransition(bool bOpen);
    void FinishTransition(bool bOpen);

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UStaticMeshComponent> DoorMesh;

    UPROPERTY(EditDefaultsOnly, meta=(ClampMin="0.1"))
    float TransitionSeconds = 1.f;

    FTimerHandle TransitionTimer;
};
```

#### Implement the door

`MyTimedDoor.cpp`:

```cpp
#include "MyTimedDoor.h"

#include "Components/StaticMeshComponent.h"
#include "TimerManager.h"

AMyTimedDoor::AMyTimedDoor(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
    if (GetRootComponent() == nullptr)
    {
        SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("DoorRoot")));
    }

    DoorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DoorMesh"));
    DoorMesh->SetupAttachment(GetRootComponent());

    // Exactly one primitive may carry this tag.
    DoorComponentTag = TEXT("DoorLeaf");
    DoorMesh->ComponentTags.Add(DoorComponentTag);
}

void AMyTimedDoor::OpenDoor(AController* InController, APawn* InPawn, const bool bIgnoreRestrictions)
{
    const ELimenDoorState Previous = GetDoorState();
    Super::OpenDoor(InController, InPawn, bIgnoreRestrictions);
    // A listener may have finished or reversed the transition inside Super.
    if (Previous != ELimenDoorState::Opening && GetDoorState() == ELimenDoorState::Opening)
    {
        StartTransition(true);
    }
}

void AMyTimedDoor::CloseDoor(AController* InController, APawn* InPawn)
{
    const ELimenDoorState Previous = GetDoorState();
    Super::CloseDoor(InController, InPawn);
    if (Previous != ELimenDoorState::Closing && GetDoorState() == ELimenDoorState::Closing)
    {
        StartTransition(false);
    }
}

void AMyTimedDoor::OpenDoorWithoutAnimation(AController* InController, APawn* InPawn, const bool bIgnoreRestrictions)
{
    GetWorldTimerManager().ClearTimer(TransitionTimer);
    Super::OpenDoorWithoutAnimation(InController, InPawn, bIgnoreRestrictions);
    ApplyPose(true);
}

void AMyTimedDoor::CloseDoorWithoutAnimation(AController* InController, APawn* InPawn)
{
    GetWorldTimerManager().ClearTimer(TransitionTimer);
    Super::CloseDoorWithoutAnimation(InController, InPawn);
    ApplyPose(false);
}

void AMyTimedDoor::ApplyPose(const bool bOpen)
{
    // Navigation relevance is handled by the base class through DoorComponentTag.
    DoorMesh->SetRelativeRotation(FRotator(0.f, bOpen ? 90.f : 0.f, 0.f));
}

void AMyTimedDoor::StartTransition(const bool bOpen)
{
    // Reusing the handle cancels the interrupted transition.
    GetWorldTimerManager().SetTimer(
        TransitionTimer,
        FTimerDelegate::CreateUObject(this, &AMyTimedDoor::FinishTransition, bOpen),
        TransitionSeconds,
        false);
}

void AMyTimedDoor::FinishTransition(const bool bOpen)
{
    ApplyPose(bOpen);
    NotifyAnimationFinished(bOpen);
}
```

Assign a static mesh to `DoorMesh` in a Blueprint child or on the placed instance.

#### Drive and observe the door

`MyDoorWatcher.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Doors/LimenDoorBase.h"
#include "MyDoorWatcher.generated.h"

UCLASS()
class MYGAME_API AMyDoorWatcher : public AActor
{
    GENERATED_BODY()

public:
    UPROPERTY(EditInstanceOnly, Category="Doors")
    TObjectPtr<ALimenDoorBase> Door;

protected:
    virtual void BeginPlay() override;

private:
    void OpenWatchedDoor();
    void HandleDoorStateChanged(ELimenDoorState NewState);
};
```

`MyDoorWatcher.cpp`:

```cpp
#include "MyDoorWatcher.h"

#include "TimerManager.h"

void AMyDoorWatcher::BeginPlay()
{
    Super::BeginPlay();

    if (!IsValid(Door))
    {
        return;
    }

    Door->OnDoorStateChanged.AddUObject(this, &AMyDoorWatcher::HandleDoorStateChanged);

    // Delay the request so the door has applied its own start state.
    FTimerHandle OpenTimer;
    GetWorldTimerManager().SetTimer(OpenTimer, this, &AMyDoorWatcher::OpenWatchedDoor, 1.f, false);
}

void AMyDoorWatcher::OpenWatchedDoor()
{
    if (IsValid(Door))
    {
        Door->OpenDoor();
    }
}

void AMyDoorWatcher::HandleDoorStateChanged(const ELimenDoorState NewState)
{
    UE_LOG(LogTemp, Log, TEXT("Door state: %s"), *UEnum::GetValueAsString(NewState));
}
```

### Blueprint alternative

1. Create a Blueprint class with `ALimenDoorBase` as its parent.
2. Add the door mesh. To have navigation follow the door, give one primitive a component tag and enter the same value in **Door Component Tag**.
3. Implement **Set Door Open Without Animation** and **Set Door Close Without Animation** to snap the mesh to its pose.
4. Implement **Door Open Animation** to **Play** a Timeline, and **Door Close Animation** to **Reverse** it. Do not use *from start* or *from end*, so that reversing mid-movement continues from the current position.
5. From the Timeline's **Finished** pin, call **Notify Animation Finished**. Set **Is Open Animation** to true when the Timeline's **Direction** is *Forward*.

## Verification

1. Place `AMyTimedDoor` and `AMyDoorWatcher` in a level and assign the watcher's **Door** reference.
2. Play in the editor. After about one second, the log shows `ELimenDoorState::Opening`.
3. After `TransitionSeconds`, the mesh rotates and the log shows `ELimenDoorState::Open`.

The initial `Closed` broadcast appears only if the watcher begins play before the door.

## Common Pitfalls

* **Door stuck in `Opening` or `Closing`.** `NotifyAnimationFinished` was never called.
* **Wrong state after reversing.** The interrupted animation or timer still reported completion.
* **Request made before `BeginPlay` is lost.** The door applies `bStartOpen` in its own `BeginPlay`.
* **Interaction does nothing.** The state is `Undefined`, or you are using `ALimenLockDoor`, which ignores generic door interaction.
* **Assertion at `BeginPlay` or when the door settles.** More than one primitive carries `DoorComponentTag`.
* **Player interaction is not wired up.** This module only reacts to `Interact`. The interacting side is provided by `LimenInteraction`.

  <!-- TODO: verify the ALimenInteractable setup required for a player to trigger Interact (LimenInteraction module) -->

## Next Steps
* [Architecture: Door State](limen-doors-system-door-state.md)
* [`ALimenDoorBase` API Reference](limen-doors-api-alimen-door-base.md)
* [Add locks and keys](limen-doors-quickstart-locks-and-keys.md)
* [Module Overview](limen-doors-overview.md)
