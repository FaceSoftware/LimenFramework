# Puzzle Evaluation

This example builds a door that opens when two levers are both on.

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
- **Required Setup:** A `PuzzleDefinition` data asset. In the Content Browser, create a **Data Asset**, pick `PuzzleDefinition`, and fill it in:

 Field | Value |
:--- | :--- |
`PuzzleElementIds` | `LeverA`, `LeverB` |
`Graph[0].NodeId` | `BothLevers` |
`Graph[0].InputIDs` | `LeverA`, `LeverB` |
`Graph[0].Operator` | `And` |
`OutputId` | `BothLevers` |

## Minimal C++ Integration

### 1. Include the Required Headers

```cpp
#include "Components/LimenPuzzleController.h"
#include "Components/LimenPuzzleElementComponent.h"
```

### 2. The Lever

```cpp
// MyPuzzleLever.h
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MyPuzzleLever.generated.h"

class ULimenPuzzleElementComponent;

UCLASS()
class MYGAME_API AMyPuzzleLever : public AActor
{
	GENERATED_BODY()

public:
	AMyPuzzleLever();

	/** Server only: the controller listens for changes on authority. */
	UFUNCTION(BlueprintCallable, Category = "Puzzle")
	void Pull();

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Puzzle")
	TObjectPtr<ULimenPuzzleElementComponent> PuzzleElement;
};
```

```cpp
// MyPuzzleLever.cpp
#include "MyPuzzleLever.h"

#include "Components/LimenPuzzleElementComponent.h"
#include "Components/SceneComponent.h"

AMyPuzzleLever::AMyPuzzleLever()
{
	// Replicated, so HasAuthority() is false on clients.
	bReplicates = true;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	PuzzleElement = CreateDefaultSubobject<ULimenPuzzleElementComponent>(TEXT("PuzzleElement"));
}

void AMyPuzzleLever::Pull()
{
	if (!HasAuthority()) return;

	PuzzleElement->SetActive(!PuzzleElement->IsActive());
}
```

### 3. The Door

```cpp
// MyPuzzleDoor.h
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MyPuzzleDoor.generated.h"

class ULimenPuzzleController;

UCLASS()
class MYGAME_API AMyPuzzleDoor : public AActor
{
	GENERATED_BODY()

public:
	AMyPuzzleDoor();

	virtual void PostInitializeComponents() override;

	/** Server only: restarts the timer gate (see Timer Gates below). */
	UFUNCTION(BlueprintCallable, Category = "Puzzle")
	void ResetPuzzle();

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Puzzle")
	TObjectPtr<ULimenPuzzleController> PuzzleController;

	UFUNCTION()
	void HandlePuzzleStateChanged(bool bIsSolved);

	UFUNCTION()
	void HandleElementUpdated(ULimenPuzzleController* Component);
};
```

```cpp
// MyPuzzleDoor.cpp
#include "MyPuzzleDoor.h"

#include "Components/LimenPuzzleController.h"
#include "Components/SceneComponent.h"

AMyPuzzleDoor::AMyPuzzleDoor()
{
	// The controller component replicates by default; the actor must replicate too.
	bReplicates = true;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	PuzzleController = CreateDefaultSubobject<ULimenPuzzleController>(TEXT("PuzzleController"));
}

void AMyPuzzleDoor::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	// Bind before BeginPlay so the initial evaluation is not missed.
	PuzzleController->OnPuzzleStateChanged.AddUniqueDynamic(this, &ThisClass::HandlePuzzleStateChanged);
	PuzzleController->OnPuzzleElementUpdated.AddUniqueDynamic(this, &ThisClass::HandleElementUpdated);
}

void AMyPuzzleDoor::ResetPuzzle()
{
	// Ignored by the controller without authority.
	PuzzleController->ResetTimerGate(TEXT("BothLevers"));
}

void AMyPuzzleDoor::HandlePuzzleStateChanged(bool bIsSolved)
{
	// Runs on the server and on clients. Open or close the door here.
	UE_LOG(LogTemp, Log, TEXT("Puzzle solved: %s"), bIsSolved ? TEXT("true") : TEXT("false"));
}

void AMyPuzzleDoor::HandleElementUpdated(ULimenPuzzleController* Component)
{
	// Server only.
	UE_LOG(LogTemp, Log, TEXT("Puzzle progress: %.2f"), Component->GetCompletionNormalized());
}
```

### 4. Place and Configure

1. Place one `MyPuzzleDoor` and two `MyPuzzleLever`s in the level.
2. On each lever, select the `PuzzleElement` component and set **Element Id** to `LeverA` and `LeverB`.
3. On the door, select the `PuzzleController` component and assign your asset to **Puzzle Definition**.

`PuzzleDefinition` is a protected property with no setter. Assign it in the editor, or from a controller subclass before `Super::BeginPlay()`.

### 5. Optional: Timer Gates

To require both levers to stay on for two seconds, change the node in your asset. No extra code is needed, because the controller schedules its own timers.

 Field | Value |
:--- | :--- |
`Graph[0].Operator` | `TimerGate` |
`Graph[0].Duration` | `2.0` |
`Graph[0].bLatch` | `true` to keep the door open after it first opens |

`ResetPuzzle()` clears the gate. If both levers are still on, the door closes and opens again after another two seconds.

## Verification

With the `And` node:

1. Play in the editor and call `Pull()` on one lever (on the server). The log shows `Puzzle progress: 0.50`.
2. Call `Pull()` on the second lever. The log shows `Puzzle solved: true`, then `Puzzle progress: 1.00`.
3. Pull either lever again. The log shows `Puzzle solved: false`, then `Puzzle progress: 0.50`.

With the `TimerGate` node, step 2 logs only `Puzzle progress: 1.00`, and `Puzzle solved: true` follows about two seconds later.

In a client-server session, the client log shows only the `Puzzle solved` lines.

The module's own tests run from the automation window with the filter `Limen.Puzzles`.

## Common Pitfalls

- **Nothing fires:** check that the definition is assigned, that every identifier in `PuzzleElementIds` matches an element exactly, and that `OutputId` names a node or element.
- **Runtime-spawned levers are ignored:** elements are bound once, at the controller's `BeginPlay()`. Spawn and name them before that.
- **Streamed levels:** elements in a level that is not loaded yet are not bound.
- **Client interaction does nothing:** change element state on the server, for example through a server RPC owned by the player.
- **Clients never see the result:** the owning actor must replicate. A non-replicated actor has authority on each machine and evaluates on its own.
- **Assert on play:** do not enable **Auto Activate** on an element component. To start a lever in the on position, call `Activate()` in server code.
- **Solved too early:** an `And` node with no inputs, or an `AtLeast` node with `Threshold` 0, is always true.
- **Unexpected result:** check the graph for nodes that depend on each other in a loop. Loops are not reported.
- **Progress is full but the door is closed:** `GetCompletionNormalized()` counts active elements and ignores the graph and its timers.

## Next Steps

* [Architecture: Puzzle Evaluation](limen-modular-puzzles-system-puzzle-evaluation.md)
* [`ULimenPuzzleController` API Reference](limen-modular-puzzles-api-ulimen-puzzle-controller.md)
* [Module Overview](limen-modular-puzzles-overview.md)
