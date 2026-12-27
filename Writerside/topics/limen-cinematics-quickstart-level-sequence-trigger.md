# Level Sequence Trigger

## Prerequisites

- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"LimenCinematics"` and the modules whose types you use directly to your `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[]
  {
      "Core", "CoreUObject", "Engine",
      "LevelSequence", "MovieScene",
      "LimenCore", "LimenSaveSystem", "LimenCinematics"
  });
  ```
- **Required Setup:** A Level Sequence asset. To persist the fired state, your project also needs `LimenSaveSystem` set up to save level actors.

The trigger works without C++: place a `LimenLevelSequenceTrigger`, size its box, and assign **Level Sequence To Play**. The example below adds a player-only filter and a listener.

## Minimal C++ Integration

### 1. Player-Only Trigger

The built-in class filter matches exact classes only, so filter in an override and leave `ActorsAllowedToTrigger` empty.

```cpp
// MyPlayerCutsceneTrigger.h
#pragma once

#include "CoreMinimal.h"
#include "Actors/LimenLevelSequenceTrigger.h"
#include "MyPlayerCutsceneTrigger.generated.h"

UCLASS()
class MYGAME_API AMyPlayerCutsceneTrigger : public ALimenLevelSequenceTrigger
{
	GENERATED_BODY()

public:
	AMyPlayerCutsceneTrigger();

protected:
	virtual void TriggerBoxBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
										UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
										const FHitResult& SweepResult) override;
};
```

```cpp
// MyPlayerCutsceneTrigger.cpp
#include "MyPlayerCutsceneTrigger.h"

#include "Components/BoxComponent.h"
#include "GameFramework/Pawn.h"

AMyPlayerCutsceneTrigger::AMyPlayerCutsceneTrigger()
{
	TriggerBox->InitBoxExtent(FVector(200.f, 200.f, 150.f));
}

void AMyPlayerCutsceneTrigger::TriggerBoxBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
													  UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
													  bool bFromSweep, const FHitResult& SweepResult)
{
	const APawn* Pawn = Cast<APawn>(OtherActor);
	if (!Pawn || !Pawn->IsPlayerControlled()) return;

	Super::TriggerBoxBeginOverlap(OverlappedComponent, OtherActor, OtherComp, OtherBodyIndex, bFromSweep, SweepResult);
}
```

Do not repeat `UFUNCTION()` on the override.

### 2. Include the Required Headers for a Listener

```cpp
// MyCutsceneListener.h
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Actors/LimenLevelSequenceTrigger.h"
#include "MyCutsceneListener.generated.h"

UCLASS()
class MYGAME_API AMyCutsceneListener : public AActor
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(EditInstanceOnly, Category = "Cinematic")
	TObjectPtr<ALimenLevelSequenceTrigger> Trigger;

	UFUNCTION()
	void HandleTriggered(AActor* TriggeringActor);
};
```

### 3. Core Usage

```cpp
// MyCutsceneListener.cpp
#include "MyCutsceneListener.h"

void AMyCutsceneListener::BeginPlay()
{
	Super::BeginPlay();

	if (Trigger)
	{
		Trigger->OnTriggered.AddUniqueDynamic(this, &ThisClass::HandleTriggered);
	}
}

void AMyCutsceneListener::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Trigger)
	{
		Trigger->OnTriggered.RemoveDynamic(this, &ThisClass::HandleTriggered);
	}

	Super::EndPlay(EndPlayReason);
}

void AMyCutsceneListener::HandleTriggered(AActor* TriggeringActor)
{
	UE_LOG(LogTemp, Log, TEXT("Cutscene started by %s"), *GetNameSafe(TriggeringActor));
}
```

To arm a trigger later (for example after a quest step), untick **Start Enabled** and call `Trigger->SetTriggerEnabled(true)` after it has begun play.

## Verification

1. Place the trigger, assign a sequence, and walk the player pawn into the box.
2. The sequence plays and the listener logs one line to `LogTemp`.
3. With default settings, walking in again does nothing and `IsEnabled()` returns `false`.

The automation test `Limen.Core.Cinematics.TriggerMissingAssetAndLifecycle` covers these rules.

## Common Pitfalls

- **Nothing happens:** check that a sequence is assigned, the trigger is enabled, and the box and the other actor both generate overlap events.
- **Allowed class ignored:** `ActorsAllowedToTrigger` needs the exact class, such as your character Blueprint.
- **Trigger still in the level:** `bDestroyAfterFinish` does not destroy the actor. If you destroy it yourself in a `SequenceFinished()` override, first check how your save setup treats destroyed actors.
- **Enabling too early:** `BeginPlay()` overwrites earlier `SetTriggerEnabled` calls. It applies `bStartEnabled`, or disables a trigger that save data marks as consumed.
- **Fires again after loading:** check that `UniqueId` is unique and stable, and that your save setup includes the trigger.
- **Replays:** to allow repeats, untick **Destroy After Finish** first, then tick **Allow Multiple Execution**.

## Next Steps

* [Architecture: Level Sequence Trigger](limen-cinematics-system-level-sequence-trigger.md)
* [`ALimenLevelSequenceTrigger` API Reference](limen-cinematics-api-a-limen-level-sequence-trigger.md)
* [Module Overview](limen-cinematics-overview.md)
