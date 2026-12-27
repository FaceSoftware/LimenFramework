# Puzzle Mode

This example puts the listener on a player controller, blends the camera to the puzzle actor, and blocks movement while the puzzle is open.

## Prerequisites

- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"LimenModularPuzzles"` to your `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[]
  {
      "Core", "CoreUObject", "Engine",
      "LimenModularPuzzles"
  });
  ```

## Minimal C++ Integration

### 1. Include the Required Headers

```cpp
#include "Components/LimenPuzzleModeListener.h"
```

### 2. Core Usage

```cpp
// MyPlayerController.h
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "MyPlayerController.generated.h"

class ULimenPuzzleModeListener;

UCLASS()
class MYGAME_API AMyPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AMyPlayerController();

	UFUNCTION(BlueprintCallable, Category = "Puzzle")
	void EnterPuzzle(AActor* PuzzleActor);

	UFUNCTION(BlueprintCallable, Category = "Puzzle")
	void ExitPuzzle();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Puzzle")
	TObjectPtr<ULimenPuzzleModeListener> PuzzleModeListener;

	UFUNCTION()
	void HandlePuzzleModeChanged(const bool bPuzzleModeActive, AActor* PuzzleActor);
};
```

```cpp
// MyPlayerController.cpp
#include "MyPlayerController.h"

#include "Components/LimenPuzzleModeListener.h"
#include "GameFramework/Pawn.h"

AMyPlayerController::AMyPlayerController()
{
	PuzzleModeListener = CreateDefaultSubobject<ULimenPuzzleModeListener>(TEXT("PuzzleModeListener"));
}

void AMyPlayerController::BeginPlay()
{
	Super::BeginPlay();

	PuzzleModeListener->OnPuzzleModeChanged.AddUniqueDynamic(this, &ThisClass::HandlePuzzleModeChanged);
}

void AMyPlayerController::EnterPuzzle(AActor* PuzzleActor)
{
	if (!IsLocalController() || !IsValid(PuzzleActor)) return;

	// Leave first so every enter is paired with an exit.
	if (PuzzleModeListener->IsPuzzleModeActive())
	{
		ExitPuzzle();
	}

	PuzzleModeListener->SetPuzzleMode(true, PuzzleActor);
}

void AMyPlayerController::ExitPuzzle()
{
	PuzzleModeListener->SetPuzzleMode(false);
}

void AMyPlayerController::HandlePuzzleModeChanged(const bool bPuzzleModeActive, AActor* PuzzleActor)
{
	// Also runs when the listener leaves because the puzzle actor ended play.
	SetIgnoreMoveInput(bPuzzleModeActive);
	bShowMouseCursor = bPuzzleModeActive;
	SetViewTargetWithBlend(bPuzzleModeActive ? PuzzleActor : GetPawn(), 0.3f);
}
```

Call `EnterPuzzle` from your interaction code on the owning client. If the interaction is resolved on the server, forward it with a client RPC first; the listener does not replicate.

## Verification

1. Call `EnterPuzzle` with an actor in the level. The view blends to it, the cursor appears, movement input is ignored, and `IsPuzzleModeActive()` returns `true`.
2. Call `ExitPuzzle`. The view returns to the pawn and `IsPuzzleModeActive()` returns `false`.
3. Enter again and destroy the puzzle actor. The listener leaves puzzle mode by itself and the handler restores the view and input.

## Common Pitfalls

- **Entering does nothing:** `SetPuzzleMode(true)` needs a valid actor. Without one, `LogTemp` shows `SetPuzzleMode(true) requires a valid puzzle actor.`
- **Actor is null on exit:** `SetPuzzleMode(false)` and the automatic exit both broadcast a null actor. Store the actor on enter if you need it on exit.
- **Movement stays blocked after switching puzzles:** switching directly from one actor to another sends two enter events and no exit. Leave first.
- **No exit when the listener goes away:** destroying the component or its owner broadcasts nothing. Restore any global state yourself.
- **Remote players:** setting the mode on the server does not change anything on the client.

## Next Steps

* [Architecture: Puzzle Mode](limen-modular-puzzles-system-puzzle-mode.md)
* [`ULimenPuzzleModeListener` API Reference](limen-modular-puzzles-api-ulimen-puzzle-mode-listener.md)
* [Module Overview](limen-modular-puzzles-overview.md)
