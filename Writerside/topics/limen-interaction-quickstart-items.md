# Items and Item Actions

## Prerequisites
- **Plugin:** `LimenInteraction` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add the following to your target's `.Build.cs`. `NetCore` is needed because the item headers include fast-array types and `LimenInteraction` links it privately. If you also subclass `ULimenItemWidget` or `ULimenItemSelectionWidget`, add `"UMG"` and `"LimenWidgets"`, which are private dependencies too.
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "GameplayTags", "NetCore", "LimenCore", "LimenSaveSystem", "LimenInteraction" });
  ```
- **Required Setup:** A detector on the player ([Interaction Detection](limen-interaction-quickstart-interaction-detection.md)) and a `ULimenInventoryComponent` on the pawn ([Inventory](limen-interaction-quickstart-inventory.md)).

## Minimal C++ Integration

The example creates a potion with one action. Interacting with it moves it into the pawn's inventory.

### 1. Include the Required Headers
```cpp
#include "Items/LimenItemBase.h"                               // ALimenItemBase, item tags
#include "ItemActions/LimenItemAction.h"                       // ULimenItemAction
#include "Components/Interactable/LimenInteractableComponent.h" // ULimenInteractableComponent
#include "Components/LimenInventoryComponent.h"                // ULimenInventoryComponent
```

### 2. Define an Action

```cpp
// MyDrinkAction.h
#pragma once

#include "CoreMinimal.h"
#include "ItemActions/LimenItemAction.h"
#include "MyDrinkAction.generated.h"

UCLASS()
class UMyDrinkAction : public ULimenItemAction
{
	GENERATED_BODY()

public:
	UMyDrinkAction();
	virtual void ActivateAction(AController* InController, APawn* InPawn) override;
};
```

```cpp
// MyDrinkAction.cpp
#include "MyDrinkAction.h"

#include "Items/LimenItemBase.h"

UMyDrinkAction::UMyDrinkAction()
{
	ActionDisplayName = NSLOCTEXT("MyGame", "Drink", "Drink");
	ActionDescription = NSLOCTEXT("MyGame", "DrinkDesc", "Restores health.");
}

void UMyDrinkAction::ActivateAction(AController* InController, APawn* InPawn)
{
	// On clients, GetBoundItem() falls back to the action's outer item.
	UE_LOG(LogTemp, Display, TEXT("Drinking %s"), *GetNameSafe(GetBoundItem()));
}
```

### 3. Define the Item

```cpp
// MyPotion.h
#pragma once

#include "CoreMinimal.h"
#include "Items/LimenItemBase.h"
#include "MyPotion.generated.h"

class ULimenInteractableComponent;
class UStaticMeshComponent;

UCLASS()
class AMyPotion : public ALimenItemBase
{
	GENERATED_BODY()

public:
	AMyPotion();
	virtual UStaticMeshComponent* GetStaticMesh() const override;

protected:
	virtual void Interact(AController* InController, APawn* InPawn) override;

private:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<ULimenInteractableComponent> Area;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Mesh;
};
```

```cpp
// MyPotion.cpp
#include "MyPotion.h"

#include "Components/StaticMeshComponent.h"
#include "Components/Interactable/LimenInteractableComponent.h"
#include "Components/LimenInventoryComponent.h"
#include "GameFramework/Pawn.h"
#include "MyDrinkAction.h"

AMyPotion::AMyPotion()
{
	bReplicates = true;

	Area = CreateDefaultSubobject<ULimenInteractableComponent>(TEXT("Area"));
	if (GetRootComponent()) { Area->SetupAttachment(GetRootComponent()); }
	else { RootComponent = Area; }
	Area->SetBoxExtent(FVector(20.f));

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Area);

	DisplayName = NSLOCTEXT("MyGame", "Potion", "Potion");
	ItemTags.AddTag(Limen::Interaction::ItemTags::Discard);
	ItemActionsClass.Add(UMyDrinkAction::StaticClass());
}

UStaticMeshComponent* AMyPotion::GetStaticMesh() const
{
	return Mesh;
}

void AMyPotion::Interact(AController* InController, APawn* InPawn)
{
	Super::Interact(InController, InPawn);

	// PickUp and inventory changes belong to the authority.
	if (!HasAuthority() || !InPawn) { return; }

	ULimenInventoryComponent* Inventory = InPawn->FindComponentByClass<ULimenInventoryComponent>();
	if (Inventory && Inventory->AddItem(this))
	{
		PickUp(InController, InPawn); // Deactivates the interactable.
		SetActorHiddenInGame(true);
		SetActorEnableCollision(false);
	}
}
```

### 4. Run an Action

```cpp
void UseFirstAction(ALimenItemBase* Item, AController* Controller, APawn* Pawn)
{
	for (ULimenItemAction* Action : Item->GetItemActions())
	{
		if (Action && Action->CanPerformAction())
		{
			Action->ActivateAction(Controller, Pawn);
			break;
		}
	}
}
```

## Verification

1. Interact with the potion. It disappears and can no longer be targeted.
2. The inventory's `OnItemAdded` fires with the potion.
3. Calling `UseFirstAction` on the server logs `Drinking MyPotion_...`. The module has no action RPC, so a client that wants to drink must send its own server request.

## Common Pitfalls

* **Expecting automatic pickup.** The base `Interact` does nothing beyond state tracking.
* **Calling `PickUp` or `Drop` on a client.** Both assert on authority.
* **Actor stays visible.** `PickUp` only deactivates interactables; hide or attach the actor yourself.
* **Quantity above 1.** At add time the list inventory spawns `ItemQuantity - 1` extra actors of the same class and sets every instance's quantity to 1. The extras are not picked up or hidden automatically; handle each one from `OnItemAdded`.
* **Item widgets.** `ItemBound` is a C++ virtual with an empty default, so override it in a `ULimenItemWidget` subclass to fill the UI. It can receive null if the widget is constructed before `BindItem`.
* **Initializing actions.** `SetupAction` runs on the authority only. Do not rely on state set up there when running on a client.
* **Replication.** Without `bReplicates`, clients cannot resolve the item reference in replicated inventories.

## Next Steps
* [Architecture: Items and Item Actions](limen-interaction-system-items.md)
* [`ALimenItemBase` API Reference](limen-interaction-api-alimen-item-base.md)
* [Quick Start: Inventory](limen-interaction-quickstart-inventory.md)
