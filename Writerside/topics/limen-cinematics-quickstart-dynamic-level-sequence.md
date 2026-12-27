# Dynamic Level Sequence

## Prerequisites

- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"LimenCinematics"` and the modules whose types you use directly to your `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[]
  {
      "Core", "CoreUObject", "Engine",
      "LevelSequence", "MovieScene",
      "LimenCinematics"
  });
  ```
- **Required Setup:** A Level Sequence asset, assigned to **Level Sequence Asset** on the component.

## Minimal C++ Integration

### 1. Include the Required Headers

```cpp
// MySequenceProp.h
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/LimenDynamicLevelSequenceComponent.h"
#include "MySequenceProp.generated.h"

UCLASS()
class MYGAME_API AMySequenceProp : public AActor
{
	GENERATED_BODY()

public:
	AMySequenceProp();

	UFUNCTION(BlueprintCallable, Category = "Cinematic")
	void PlayIntro();

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cinematic")
	TObjectPtr<ULimenDynamicLevelSequenceComponent> SequenceComponent;

	UFUNCTION()
	void HandleIntroFinished();
};
```

### 2. Core Usage

```cpp
// MySequenceProp.cpp
#include "MySequenceProp.h"

#include "LevelSequencePlayer.h"

AMySequenceProp::AMySequenceProp()
{
	SequenceComponent = CreateDefaultSubobject<ULimenDynamicLevelSequenceComponent>(TEXT("SequenceComponent"));
}

void AMySequenceProp::PlayIntro()
{
	// Auto-activation normally built the player already. Rebuild only if it is missing.
	if (!SequenceComponent->GetSequencePlayer())
	{
		SequenceComponent->Activate(true);
	}

	ULevelSequencePlayer* Player = SequenceComponent->GetSequencePlayer();
	if (!Player) return; // No asset assigned, or the load failed.

	Player->OnFinished.AddUniqueDynamic(this, &ThisClass::HandleIntroFinished);
	SequenceComponent->PlaySequence(); // Starts on the next tick.
}

void AMySequenceProp::HandleIntroFinished()
{
	UE_LOG(LogTemp, Log, TEXT("Intro finished on %s"), *GetName());
}
```

Call `PlayIntro()` from `BeginPlay` or any later gameplay event. To stop, call `SequenceComponent->StopSequence()`. To release the player and sequence actor, call `SequenceComponent->Deactivate()`.

## Verification

1. Place the actor, assign a sequence to its component, and call `PlayIntro()`.
2. The sequence starts one tick later, and `IsPlaying()` returns `true`.
3. On completion, `IsPlaying()` returns `false` and the message appears in `LogTemp`.
4. After `Deactivate()`, `GetSequencePlayer()` returns `nullptr`.

The automation test `Limen.Core.Cinematics.DynamicMissingAssetPendingStopAndTeardown` covers the failure and cleanup paths.

## Common Pitfalls

- **`PlaySequence()` does nothing:** the component is inactive or has no player. It does not activate or load by itself.
- **Checking state immediately:** `IsPlaying()` is still `false` in the same frame as `PlaySequence()`.
- **Using `IsActive()` as readiness:** a failed load can leave the component active without a player.
- **Lost bindings:** every setup creates a new player, so bind again after reactivating. The example does this on each call.
- **Load hitches:** activation loads the asset synchronously. If that matters, preload the asset, or disable **Auto Activate** and activate at a safe moment.

## Next Steps

* [Architecture: Dynamic Level Sequence](limen-cinematics-system-dynamic-level-sequence.md)
* [`ULimenDynamicLevelSequenceComponent` API Reference](limen-cinematics-api-u-limen-dynamic-level-sequence-component.md)
* [Module Overview](limen-cinematics-overview.md)
