# Grid Inventory

## Prerequisites
- **Plugin:** `LimenInteraction` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add the following to your target's `.Build.cs`. `LimenInteraction` links the engine UI modules and `NetCore` privately, so list them yourself. If you also subclass the grid cell, item or decorator widgets in C++, add `"LimenWidgets"`.
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "UMG", "Slate", "SlateCore", "GameplayTags", "NetCore", "LimenCore", "LimenSaveSystem", "LimenInteraction" });
  ```
- **Required Setup:** No Gameplay Tags, Project Settings or INI entries are needed.
  * A **`ULimenGridItemDatabase` data asset** with one definition for every exact item class you will store:
    * `Class`: an actor class implementing `ILimenInventoryItem`, such as your `ALimenItemBase` subclass.
    * `Size`: width and height in cells, both at least 1.
    * `Icon`: the image shown while dragging. Set its **tint alpha above 0**; new definitions use a transparent tint.
    * `bCanStack` and `StackLimit`: optional stacking.
  * For UI: a Widget Blueprint derived from the screen class below that contains a **Grid Inventory** widget named `GridView`. Assign `CellWidget` (a `ULimenGridCellWidget` Blueprint) and `ItemDisplayWidget` (a `ULimenGridItemWidget` Blueprint). `DragDropDecoratorWidget` is optional.
  * For multiplayer: the inventory's owner and the item actors must replicate.

## Minimal C++ Integration

### 1. Include the Required Headers
```cpp
#include "Components/LimenGridInventoryComponent.h" // Also includes the database and ALimenItemBase
#include "DataAssets/LimenGridItemDatabase.h"
```

### 2. Store, Remove and Move Items

```cpp
// MyGridBag.h
#pragma once

#include "CoreMinimal.h"
#include "Components/LimenGridInventoryComponent.h"
#include "MyGridBag.generated.h"

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class UMyGridBag : public ULimenGridInventoryComponent
{
	GENERATED_BODY()

public:
	UMyGridBag();

	/** Server only. Adds the item if it is registered and fits. */
	bool TryStore(ALimenItemBase* Item);

	/** Server only. Removes this exact instance. */
	bool TryRemove(ALimenItemBase* Item);

	/** Lets the owning client request a move. */
	UFUNCTION(Server, Reliable)
	void ServerMoveItem(ALimenItemBase* Item, int32 X, int32 Y, bool bRotate);
};
```

```cpp
// MyGridBag.cpp
#include "MyGridBag.h"

#include "GameFramework/Actor.h"

UMyGridBag::UMyGridBag()
{
	Size = FIntVector2(8, 4); // Assign ItemDatabase in the component's details panel.
}

bool UMyGridBag::TryStore(ALimenItemBase* Item)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || !Item) { return false; }

	// False without a database or a definition for the exact class, when full, or when already stored.
	if (!AddItem(Item)) { return false; }

	const FIntVector2 Coordinates = GetItemCoordinates(Item);
	UE_LOG(LogTemp, Display, TEXT("Stored %s at (%d, %d)"), *Item->GetName(), Coordinates.X, Coordinates.Y);
	return true;
}

bool UMyGridBag::TryRemove(ALimenItemBase* Item)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || !Item) { return false; }

	return GetItem(FItemScriptInterface(Item));
}

void UMyGridBag::ServerMoveItem_Implementation(ALimenItemBase* Item, int32 X, int32 Y, bool bRotate)
{
	if (!Item) { return; } // MoveItem asserts on null.

	// Rejects items that are not stored here and placements that don't fit.
	MoveItem(Item, FIntVector2(X, Y), bRotate);
}
```

A successful `TryStore` only records the item. Call `PickUp` and hide the actor as shown in the [Items Quick Start](limen-interaction-quickstart-items.md).

`ServerMoveItem` only runs on the server when the calling client owns the component's actor, such as its pawn or controller.

### 3. Show the Grid

```cpp
// MyInventoryScreen.h
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MyInventoryScreen.generated.h"

class ULimenGridInventoryComponent;
class ULimenGridInventoryWidget;

UCLASS(Abstract)
class UMyInventoryScreen : public UUserWidget
{
	GENERATED_BODY()

public:
	void ShowInventory(ULimenGridInventoryComponent* Inventory);

protected:
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<ULimenGridInventoryWidget> GridView;
};
```

```cpp
// MyInventoryScreen.cpp
#include "MyInventoryScreen.h"

// The grid widget header relies on these Slate types being declared first.
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Layout/SGridPanel.h"

#include "Components/LimenGridInventoryComponent.h"
#include "Widgets/LimenGridInventoryWidget.h"

void UMyInventoryScreen::ShowInventory(ULimenGridInventoryComponent* Inventory)
{
	if (GridView)
	{
		GridView->BindInventory(Inventory);
	}
}
```

<!-- TODO: verify whether Widgets/LimenGridInventoryWidget.h compiles standalone; it uses SCompoundWidget and SGridPanel without including them. -->

Call `ShowInventory` after the component has initialized, for example when the player opens the inventory, and pass the pawn's component (`Pawn->FindComponentByClass<UMyGridBag>()`). Passing `nullptr` unbinds the view.

## Verification

1. Call `TryStore` on the server. The log reports `(0, 0)` for the first item in an empty grid.
2. Call `ShowInventory`. The item's widget covers the cells defined by its `Size`.
3. Drag the item. Valid targets report `ValidPlacement` to the cell widgets, including targets overlapping the item's current cells. Dropping moves it.
4. Press `R` during a drag of a non-square item. The footprint rotates on the next mouse move.
5. In a client session, the client's bound view shows the server's items, and follows server moves and removals.

## Common Pitfalls

* **`AddItem` returns `false`.** Check that `Size` is set, the database is assigned and it has a row for the **exact** class. Blueprint subclasses need their own rows.
* **Invisible drag visual.** The definition's `Icon` tint is still transparent.
* **Binding too early.** Binding before the component's `InitializeComponent` asserts, because no cells exist.
* **Out-of-range coordinates.** `GetItem`, `PeekItems`, `GetCell` and `GetItemStack` assert. `CanAddItemAt`, `AddItem` and `MoveItem` reject them.
* **Null items.** `CanAddItemAt`, `CanAddStackAt`, `CanMoveItemTo` and `MoveItem` assert.
* **Destroying a stored actor.** Remove it from the grid first, or the grid keeps a dangling pointer.
* **Calling cell methods.** Don't call `FGridInventoryCell` functions (such as `GetCell(...)->IsItemRotated()`) from your module; they are not exported.
* **Item widgets for empty cells.** `CellDataSet` also runs on hidden entries with no items. Check that `Items` is not empty before reading it.
* **No cell widget class.** There is no grid background and no placement highlight.
* **Drag-and-drop on a client.** It changes only the local copy. The stock widget does not call your server RPC, so for multiplayer drive moves from your own UI through `ServerMoveItem`, or use the widget only where it runs with authority.
* **Items missing on clients.** The item actor must replicate and be relevant to that client. Hiding the actor and disabling collision can affect relevancy. <!-- TODO: verify relevancy of hidden, non-colliding item actors; consider bAlwaysRelevant or an owner. -->
* **`CanAddStackAt` / `CanAddItems` as a capacity check.** Both can overestimate; use the result of the add.
* **Stacks filling unevenly.** `AddItem` takes the first valid cell, which may be a free one before a partial stack.

## Next Steps
* [Architecture: Grid Inventory](limen-interaction-system-grid-inventory.md)
* [`ULimenGridInventoryComponent` API Reference](limen-interaction-api-ulimen-grid-inventory-component.md)
* [Quick Start: Items and Item Actions](limen-interaction-quickstart-items.md)
