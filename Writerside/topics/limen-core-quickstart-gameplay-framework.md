# Gameplay Framework

## Prerequisites

- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"LimenCore"` to `PublicDependencyModuleNames` (or `PrivateDependencyModuleNames`) in your target's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "LimenCore" });
  ```
  The example also needs `"Core"`, `"CoreUObject"`, `"Engine"`, and `"GameplayTags"`.
- **Required Setup:** Place one instance of your concrete manager in the level. The example declares its Gameplay Tag natively, so no tag config is needed.

## Minimal C++ Integration

### 1. Include the Required Headers

```cpp
#include "Actors/LimenGameplayActor.h"
#include "Actors/LimenGameplayManager.h"
#include "NativeGameplayTags.h"
```

### 2. Core Usage

<code-block lang="cpp">
<![CDATA[
// DoorGame.h
#pragma once

#include "Actors/LimenGameplayActor.h"
#include "Actors/LimenGameplayManager.h"
#include "DoorGame.generated.h"

UCLASS()
class ADoorActor : public ALimenGameplayActor
{
    GENERATED_BODY()

protected:
    virtual void BeginPlay() override;
    virtual void GameplayStateChanged() override;
};

UCLASS()
class ADoorManager : public ALimenGameplayManager
{
    GENERATED_BODY()

public:
    void OpenAllDoors();

protected:
    virtual void RegisterActors(TMap<FGameplayTag, TFunction<void(AActor*)>>& OutRegistrations) override;

private:
    void HandleDoor(ADoorActor* Door);

    TArray<TWeakObjectPtr<ADoorActor>> Doors;
};
]]>
</code-block>

<code-block lang="cpp">
<![CDATA[
// DoorGame.cpp
#include "DoorGame.h"
#include "NativeGameplayTags.h"

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Registry_Door, "Registry.Door");

void ADoorActor::BeginPlay()
{
    Super::BeginPlay();

    if (HasAuthority())
    {
        AddToGameplay(); // Leave the Undefined state.
    }

    if (ADoorManager* Manager = ALimenGameplayManager::GetGameplayManager<ADoorManager>(this))
    {
        Manager->NotifyActorRegistry(TAG_Registry_Door, this);
    }
}

void ADoorActor::GameplayStateChanged()
{
    Super::GameplayStateChanged(); // Applies visibility and collision.

    UE_LOG(LogTemp, Log, TEXT("%s state: %d"), *GetName(), static_cast<int32>(GetGameplayState()));
}

void ADoorManager::RegisterActors(TMap<FGameplayTag, TFunction<void(AActor*)>>& OutRegistrations)
{
    Super::RegisterActors(OutRegistrations);

    AddOrReplaceRegistration<ADoorActor>(TAG_Registry_Door, this, &ADoorManager::HandleDoor);
}

void ADoorManager::HandleDoor(ADoorActor* Door)
{
    if (Door)
    {
        Doors.Add(Door);
    }
}

void ADoorManager::OpenAllDoors()
{
    if (!HasAuthority())
    {
        return;
    }

    for (const TWeakObjectPtr<ADoorActor>& Door : Doors)
    {
        if (Door.IsValid())
        {
            Door->RemoveFromGameplay();
        }
    }
}
]]>
</code-block>

## Verification

* Each door logs its state once when `AddToGameplay()` runs on the server, and again on clients when the value replicates.
* After `OpenAllDoors()` on the server, the doors are hidden and non-colliding on all machines.
* `Manager->HasInitialized()` returns `true` from actor `BeginPlay` for a level-placed manager.

## Common Pitfalls

<warning>
<code>AddToGameplay()</code> and <code>RemoveFromGameplay()</code> silently do nothing on a simulated proxy, which is what most actors are on a client.
</warning>

* Spawn or place the manager before actors notify it. Early notifications are not queued.
* Do not place two managers of the same class. Both are destroyed.
* Do not rely on `GetGameMode()` inside `Start()`. Call `BindGameMode()` yourself. See the [system page](limen-core-system-gameplay-framework.md).
* `GetGameplayManager()` iterates actors. Cache the result if you call it often.
* Call `Super::GameplayStateChanged()`, or visibility and collision are not applied.

## Next Steps

* [Architecture: Gameplay Framework](limen-core-system-gameplay-framework.md)
