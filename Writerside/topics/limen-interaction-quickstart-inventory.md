# Inventory

## Prerequisites
- **Plugin:** `LimenInteraction` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add the following to your target's `.Build.cs`. `Engine` and `NetCore` are listed because the inventory headers use their types and `LimenInteraction` links them privately.
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "GameplayTags", "NetCore", "LimenCore", "LimenSaveSystem", "LimenInteraction" });
  ```
  If you also subclass one of the inventory widgets, add `"UMG"` and `"LimenWidgets"`.
- **Required Setup:** At least one replicating item class. The example reuses `AMyPotion` from the [Items Quick Start](limen-interaction-quickstart-items.md).

## Minimal C++ Integration

### 1. Include the Required Headers
```cpp
#include "Components/LimenInventoryComponent.h"
#include "Interfaces/LimenInventory.h"
```

### 2. Configure a Backpack

The capacity settings are protected, so set them in a subclass or in a Blueprint's class defaults.

```cpp
// MyBackpackComponent.h
#pragma once

#include "CoreMinimal.h"
#include "Components/LimenInventoryComponent.h"
#include "MyBackpackComponent.generated.h"

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class UMyBackpackComponent : public ULimenInventoryComponent
{
	GENERATED_BODY()

public:
	UMyBackpackComponent();
};
```

```cpp
// MyBackpackComponent.cpp
#include "MyBackpackComponent.h"

#include "MyPotion.h"

UMyBackpackComponent::UMyBackpackComponent()
{
	bLimitedSize = true;
	InventorySize = 8;
	StartingItems.Add(AMyPotion::StaticClass());
}
```

### 3. Core Usage

```cpp
// MyCarrier.h
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Interfaces/LimenInventory.h"
#include "MyCarrier.generated.h"

class UMyBackpackComponent;

UCLASS()
class AMyCarrier : public ACharacter
{
	GENERATED_BODY()

public:
	AMyCarrier();
	void DropPotion();

protected:
	virtual void BeginPlay() override;

private:
	void HandleInventoryUpdated(const TScriptInterface<ILimenInventory>& Inventory);
	void HandleItemFailedToAdd(const TScriptInterface<ILimenInventoryItem>& Item);

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UMyBackpackComponent> Backpack;
};
```

```cpp
// MyCarrier.cpp
#include "MyCarrier.h"

#include "MyBackpackComponent.h"
#include "MyPotion.h"

AMyCarrier::AMyCarrier()
{
	Backpack = CreateDefaultSubobject<UMyBackpackComponent>(TEXT("Backpack"));
}

void AMyCarrier::BeginPlay()
{
	Super::BeginPlay();

	Backpack->OnInventoryUpdated.AddUObject(this, &AMyCarrier::HandleInventoryUpdated);
	Backpack->OnItemFailedToAdd.AddUObject(this, &AMyCarrier::HandleItemFailedToAdd);

	// Starting items were added before BeginPlay and are still visible in the world.
	if (HasAuthority())
	{
		for (const TScriptInterface<ILimenInventoryItem>& Item : Backpack->PeekItems())
		{
			Item->PickUp(GetController(), this);
			Item->GetActor()->SetActorHiddenInGame(true);
			Item->GetActor()->SetActorEnableCollision(false);
		}
	}
}

void AMyCarrier::DropPotion()
{
	if (!HasAuthority()) { return; }

	// The component's overrides hide the interface templates, so call them through ILimenInventory.
	ILimenInventory& Inventory = *Backpack;

	if (AMyPotion* Potion = Inventory.GetItem<AMyPotion>())
	{
		Potion->SetActorLocation(GetActorLocation() + GetActorForwardVector() * 100.f);
		Potion->SetActorHiddenInGame(false);
		Potion->SetActorEnableCollision(true);
		Potion->Drop(GetController(), this); // Reactivates the interactable.
	}
}

void AMyCarrier::HandleInventoryUpdated(const TScriptInterface<ILimenInventory>& Inventory)
{
	// A TSubclassOf variable selects a class overload unambiguously.
	const TSubclassOf<AActor> PotionClass = AMyPotion::StaticClass();
	UE_LOG(LogTemp, Display, TEXT("Potions: %d"), Backpack->PeekItems(PotionClass).Num());
}

void AMyCarrier::HandleItemFailedToAdd(const TScriptInterface<ILimenInventoryItem>& Item)
{
	UE_LOG(LogTemp, Warning, TEXT("Could not add %s"), *GetNameSafe(Item.GetObject()));
}
```

## Verification

1. Start play. The backpack holds one potion.
2. Pick up another potion. `Potions: 2` is logged.
3. Call `DropPotion()` on the server. The count drops and a potion reappears in front of the character.
4. Fill the backpack to 8 potions and interact with one more. `Could not add ...` is logged and the potion stays in the world.
5. In a networked session, clients log the replicated counts once the item actors resolve. The failed-add message appears only where `AddItem` was called.

## Common Pitfalls

* **Binding too late.** Starting items are added during component initialization, so their delegates (including `OnItemFailedToAdd`) fire before `BeginPlay`. Override `ItemAdded` in your component subclass if you must see them.
* **Starting item placement.** Starting items are spawned without a transform and with their class's default collision handling.
* **Mutating on a client.** The component has no authority checks or RPCs. Route requests through your own server RPC.
* **Ignoring rejection.** Check the return value of `AddItem` or bind `OnItemFailedToAdd`. The delegate also fires when you add an item that is already stored, so do not destroy the item unconditionally in the handler.
* **Hidden templates.** `Backpack->GetItem<AMyPotion>()` does not resolve on the component; use an `ILimenInventory` reference.
* **Ambiguous class argument.** Passing `AMyPotion::StaticClass()` directly to `GetItem` is ambiguous; use a `TSubclassOf<AActor>` variable.
* **Stacks.** An item with quantity above 1 is split into several actors. The extra actors are not picked up or hidden for you. Do not remove them from within the add notification.
* **`LoadInventory` leftovers.** Destroy old actors yourself if they are not reused.

## Next Steps
* [Architecture: Inventory](limen-interaction-system-inventory.md)
* [`ULimenInventoryComponent` API Reference](limen-interaction-api-ulimen-inventory-component.md)
* [Quick Start: Slot Inventory](limen-interaction-quickstart-slot-inventory.md)
