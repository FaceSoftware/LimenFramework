# Grid & Placement

## Prerequisites

- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"LimenCore"` to `PublicDependencyModuleNames` (or `PrivateDependencyModuleNames`) in your target's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "LimenCore" });
  ```
  The example also needs `Core`, `CoreUObject` and `Engine`.
- **Required Setup:**
  * A tile actor Blueprint with a root component and a `ULimenAnchorPointComponent`.
  * A piece actor Blueprint with a movable root and a `ULimenSnapAnchorComponent`.

## Minimal C++ Integration

### 1. Include the Required Headers

```cpp
#include "Components/LimenGridSpawner.h"
#include "Components/LimenSnapAnchorComponent.h"
```

### 2. Core Usage

The spawner's node accessors are protected, so expose what you need from a subclass.

`BoardSpawner.h` (replace `MYGAME_API` with your module's macro):

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Components/LimenGridSpawner.h"
#include "BoardSpawner.generated.h"

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class MYGAME_API UBoardSpawner : public ULimenGridSpawner
{
	GENERATED_BODY()

public:
	UBoardSpawner();

	UFUNCTION(BlueprintCallable, Category="Board")
	bool PlacePiece(AActor* Piece, int32 X, int32 Y);

protected:
	virtual void GridCreated(const TArray<UChildActorComponent*>& InGridNode) override;
};
```

`BoardSpawner.cpp`:

```cpp
#include "BoardSpawner.h"

#include "Components/ChildActorComponent.h"
#include "Components/LimenSnapAnchorComponent.h"
#include "GameFramework/Actor.h"

UBoardSpawner::UBoardSpawner()
{
	GridX = 8;
	GridY = 8;
	GridNodeOffset = FVector2D(200.f);
}

bool UBoardSpawner::PlacePiece(AActor* Piece, int32 X, int32 Y)
{
	if (!Piece) { return false; }

	ULimenSnapAnchorComponent* Snap = Piece->FindComponentByClass<ULimenSnapAnchorComponent>();
	const AActor* Tile = GetNodeActorByCoordinate(FIntVector2(X, Y));
	if (!Snap || !Tile) { return false; }

	ULimenAnchorPointComponent* Point = Tile->FindComponentByClass<ULimenAnchorPointComponent>();
	if (!Point || Point->HasAnyAnchoredComponents()) { return false; }

	Snap->AnchorTo(Point);
	return Snap->GetCurrentAnchor() == Point;
}

void UBoardSpawner::GridCreated(const TArray<UChildActorComponent*>& InGridNode)
{
	Super::GridCreated(InGridNode);

	UE_LOG(LogTemp, Log, TEXT("Board created with %d tiles"), InGridNode.Num());
}
```

Add `UBoardSpawner` to an actor, set **Grid Node Actor Class** to the tile Blueprint, and call `PlacePiece` after `BeginPlay`.

## Verification

* The log shows `Board created with 64 tiles` when play starts.
* `PlacePiece` returns `true`, the piece's snap arrow coincides with the tile's anchor arrow, and the piece is attached to the tile.
* `LogLimen` prints `Snapped <piece> to anchor <point>.`
* A second piece on the same tile is rejected by the example's occupancy check.

## Common Pitfalls

* No node class assigned, an abstract class, or a dimension below 3: `CreateGrid` silently does nothing.
* Calling `CreateGrid` again destroys all tiles, including their actors, and their anchor records.
* Snapping replaces the piece's scale. Keep piece and tile scales at 1, or restore the scale yourself after anchoring.
* The occupancy check above is yours to keep; `ULimenAnchorPointComponent` accepts any number of snap components.
* `AnchorToActor` requires an exact `AnchorId` match and reports nothing on failure.
* An actor cannot anchor to itself.
* Arrow components are editor visuals; do not rely on them being visible in game.

## Next Steps

* [Architecture: Grid & Placement](limen-core-system-grid-placement.md)
