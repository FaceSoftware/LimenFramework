# Slot Inventory

## Prerequisites
- **Plugin:** `LimenInteraction` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add the following to your target's `.Build.cs`. `Engine` and `NetCore` are listed because the headers use their types and `LimenInteraction` links them privately.
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "GameplayTags", "NetCore", "LimenCore", "LimenSaveSystem", "LimenInteraction" });
  ```
- **Required Setup:** Replicating item actors that implement `ILimenSlotInventoryItem`.

<!-- TODO: verify that a class in another module can implement ILimenSlotInventoryItem and link; its UINTERFACE wrapper is declared without LIMENINTERACTION_API. -->

## Minimal C++ Integration

The example gives a character a `Head` slot that accepts helmets.

### 1. Include the Required Headers
```cpp
#include "Components/LimenSlotInventoryComponent.h"
#include "Interfaces/LimenSlotInventoryItem.h"
#include "Items/LimenItemBase.h"
```

### 2. Define a Slot Item

```cpp
// MyHelmet.h
#pragma once

#include "CoreMinimal.h"
#include "Interfaces/LimenSlotInventoryItem.h"
#include "Items/LimenItemBase.h"
#include "MyHelmet.generated.h"

UCLASS()
class AMyHelmet : public ALimenItemBase, public ILimenSlotInventoryItem
{
	GENERATED_BODY()

public:
	AMyHelmet() { bReplicates = true; }

	virtual TArray<FName> CompatibleSlots() const override { return { TEXT("Head") }; }
	virtual FName DefaultSlot() const override { return TEXT("Head"); }
};
```

### 3. Core Usage

```cpp
// MyWearer.h
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "MyWearer.generated.h"

class AMyHelmet;
class ILimenSlotInventoryItem;
class ULimenSlotInventoryComponent;

UCLASS()
class AMyWearer : public ACharacter
{
	GENERATED_BODY()

public:
	AMyWearer();
	bool Equip(AMyHelmet* Helmet);
	AMyHelmet* UnequipHead();

protected:
	virtual void BeginPlay() override;

private:
	void HandleSlotUpdated(const FName& SlotName, const TScriptInterface<ILimenSlotInventoryItem>& Item);

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<ULimenSlotInventoryComponent> Equipment;
};
```

```cpp
// MyWearer.cpp
#include "MyWearer.h"

#include "Components/LimenSlotInventoryComponent.h"
#include "MyHelmet.h"

AMyWearer::AMyWearer()
{
	Equipment = CreateDefaultSubobject<ULimenSlotInventoryComponent>(TEXT("Equipment"));

	// Define slots before the component initializes.
	Equipment->FindOrAddSlot(TEXT("Head")).AllowedClasses.Add(AMyHelmet::StaticClass());
}

void AMyWearer::BeginPlay()
{
	Super::BeginPlay();

	Equipment->OnSlotItemUpdated.AddUObject(this, &AMyWearer::HandleSlotUpdated);
}

bool AMyWearer::Equip(AMyHelmet* Helmet)
{
	if (!HasAuthority() || !Helmet) { return false; }

	return Equipment->AddItem(Helmet->DefaultSlot(), Helmet);
}

AMyHelmet* AMyWearer::UnequipHead()
{
	// Peek first so a type mismatch does not discard the item. Extraction returns null on clients.
	if (!Equipment->PeekItemFromSlot<AMyHelmet>(TEXT("Head"))) { return nullptr; }

	return Equipment->GetItemFromSlot<AMyHelmet>(TEXT("Head"));
}

void AMyWearer::HandleSlotUpdated(const FName& SlotName, const TScriptInterface<ILimenSlotInventoryItem>& Item)
{
	UE_LOG(LogTemp, Display, TEXT("Slot %s now holds %s"), *SlotName.ToString(), *GetNameSafe(Item.GetObject()));
}
```

## Verification

1. After `BeginPlay`, `Equipment->DoesSlotExist(TEXT("Head"))` returns `true` on the server, and on clients once the slot has replicated.
2. On the server, spawn a helmet with `GetWorld()->SpawnActor<AMyHelmet>()` and pass it to `Equip`. The call returns `true` and the helmet's name is logged on the server and on clients.
3. A second `Equip` call returns `false` while the slot is occupied.
4. `UnequipHead()` returns the helmet and logs `None`.

## Common Pitfalls

* **Equipping too early.** `AddItem` fails before the component has begun play.
* **Calling on a client.** All runtime mutations return `false` or null, or do nothing, without authority.
* **Name mismatch.** The slot name must exist and appear in `CompatibleSlots()`.
* **Expecting a swap.** Empty the slot first.
* **Typed extraction.** `GetItemFromSlot<T>` and `GetItemInterfaceFromSlot<T>` empty the slot even if the item is not a `T`.
* **No visuals.** Attach the actor and call `PickUp` yourself.
* **Destroying equipped items.** Empty the slot first; otherwise `Peek*` can return a stale reference.
* **Late slot definitions.** Use `DynamicAddSlot` for slots added during play.
* **Removing occupied slots.** `DynamicRemoveSlot` fires `OnSlotRemoved`, not `OnSlotItemUpdated`.

## Next Steps
* [Architecture: Slot Inventory](limen-interaction-system-slot-inventory.md)
* [`ULimenSlotInventoryComponent` API Reference](limen-interaction-api-ulimen-slot-inventory-component.md)
* [Quick Start: Item Holding](limen-interaction-quickstart-item-holding.md)
