# Collision Triggers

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
      "LimenTriggers"
  });
  ```

  Your subclass uses types from `CoreUObject` and `Engine` and inherits from a `LimenCore` class, so list those modules alongside `LimenTriggers`.

* **Required Setup:** None. No Gameplay Tags, Project Settings, Data Assets, or INI entries are needed.

## Minimal C++ Integration

This example is a zone that logs when a player enters or leaves, and can optionally work only once.

### 1. Include the Required Headers

```cpp
#include "Triggers/LimenTrigger.h"
```

### 2. Core Usage

`MyZoneTrigger.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Triggers/LimenTrigger.h"
#include "MyZoneTrigger.generated.h"

UCLASS(Blueprintable)
class AMyZoneTrigger : public ALimenTrigger
{
    GENERATED_BODY()

public:
    AMyZoneTrigger();

protected:
    // No UFUNCTION() here: the base class already declares it.
    virtual void ComponentBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                       UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
                                       const FHitResult& SweepResult) override;

    virtual void ComponentEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                     UPrimitiveComponent* OtherComp, int32 OtherBodyIndex) override;

private:
    UPROPERTY(EditAnywhere, Category = "Zone")
    bool bSingleUse = false;

    bool bHasTriggered = false;
};
```

`MyZoneTrigger.cpp`:

```cpp
#include "MyZoneTrigger.h"

#include "Components/BoxComponent.h"
#include "GameFramework/Pawn.h"

DEFINE_LOG_CATEGORY_STATIC(LogMyZoneTrigger, Log, All);

AMyZoneTrigger::AMyZoneTrigger()
{
    GetCollisionComponent()->InitBoxExtent(FVector(200.f, 200.f, 100.f));
}

void AMyZoneTrigger::ComponentBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                           UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
                                           const FHitResult& SweepResult)
{
    Super::ComponentBeginOverlap(OverlappedComponent, OtherActor, OtherComp, OtherBodyIndex, bFromSweep,
                                 SweepResult);

    const APawn* Pawn = Cast<APawn>(OtherActor);
    if (!Pawn || !Pawn->IsPlayerControlled() || (bSingleUse && bHasTriggered))
    {
        return;
    }

    bHasTriggered = true;
    UE_LOG(LogMyZoneTrigger, Log, TEXT("%s entered %s"), *Pawn->GetName(), *GetName());
}

void AMyZoneTrigger::ComponentEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                         UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
    Super::ComponentEndOverlap(OverlappedComponent, OtherActor, OtherComp, OtherBodyIndex);

    if (const APawn* Pawn = Cast<APawn>(OtherActor))
    {
        UE_LOG(LogMyZoneTrigger, Log, TEXT("%s left %s"), *Pawn->GetName(), *GetName());
    }
}
```

### 3. Place the Trigger

1. Compile, then drag `MyZoneTrigger` (or a Blueprint derived from it) into the level.
2. Scale the actor to fit the area. The box is the root component, so it scales with the actor.
3. Enable **Single Use** on the instance if the zone should work only once.

To spawn it at runtime instead:

```cpp
#include "Engine/World.h"
#include "MyZoneTrigger.h"

void SpawnZone(UWorld* World, const FVector& Location)
{
    if (World)
    {
        World->SpawnActor<AMyZoneTrigger>(Location, FRotator::ZeroRotator);
    }
}
```

## Verification

1. Play in editor and walk into the volume. The Output Log shows `Triggered: OnBeginOverlap` (`LogLimenCore`) followed by the `entered` line (`LogMyZoneTrigger`).
2. Walk out. The log shows `Triggered: OnEndOverlap` and the `left` line.
3. With **Single Use** enabled, walk in again. The base `Triggered: OnBeginOverlap` line still appears, but the `entered` line does not.
4. Run the console command `show Collision` to see the box.
5. To test the module itself, run the `Limen.Core.Triggers` automation tests.

## Common Pitfalls

* **Nothing fires.** The other component must also generate overlap events, and both sides' collision responses must allow an overlap.
* **`ComponentHit` never fires.** The default box profile only overlaps. Set a blocking profile, for example `GetCollisionComponent()->SetCollisionProfileName(TEXT("BlockAllDynamic"));`. A blocking pair no longer raises overlap events.
* **Forgot `Super::BeginPlay` or `Super::EndPlay`.** The base class binds and unbinds the delegates there. Overriding either without calling `Super` breaks the trigger.
* **`UFUNCTION()` on an override.** This is a compile error.
* **Blueprint child not offered.** `ALimenTrigger` is `NotBlueprintable`, so your C++ subclass needs `UCLASS(Blueprintable)`.
* **State is per machine.** `bHasTriggered` is not replicated, and the handlers run wherever the overlap is detected. Guard gameplay changes with `HasAuthority()`.
* **End events are not always exits.** Disabling collision or destroying an overlapping actor can also raise end overlap.

## Next Steps

* [Architecture: Collision Triggers](limen-triggers-system-collision-triggers.md)
* [`ALimenTrigger` API Reference](limen-triggers-api-a-limen-trigger.md)
* [Notification Triggers](limen-triggers-quickstart-notification-triggers.md)
* [Module Overview](limen-triggers-overview.md)
