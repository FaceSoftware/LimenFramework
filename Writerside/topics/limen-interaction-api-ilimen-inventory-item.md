# ILimenInventoryItem

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Interfaces/LimenInventoryItem.h"` |
 **Inherits** | None |
 **Reflection** | `UINTERFACE()` wrapper `ULimenInventoryItem`; C++ interface `ILimenInventoryItem` |

## Purpose & Role

`ILimenInventoryItem` is the interface contract for actor-like objects stored by generic and grid inventories. It provides the metadata and runtime operations needed by inventory UIs, filters and pickup systems: display details, quantity, actions, gameplay tags, mesh access, dropped state, actor access, pickup and drop. The interface contains no storage or default behavior; see `ALimenItemBase` for the supplied implementation.

## Properties

No properties or member variables are declared.

## Functions

### Item metadata and presentation
```cpp
virtual UTexture* GetItemImage() const = 0;
virtual const FText& GetDisplayName() const = 0;
virtual const FText& GetDescription() const = 0;
virtual TArray<ULimenItemAction*> GetItemActions() const = 0;
virtual int32 GetItemQuantity() const = 0;
```
* **Specifiers:** Pure virtual C++ interface methods
* **Parameters:** None.
* **Returns:** Texture, display text, action list or quantity as indicated.
* **Behavior:** These methods expose UI metadata and quantity; the contract does not prescribe whether returned text or texture references are configured, nor a quantity range.

### Gameplay-tag queries
```cpp
virtual bool HasGameplayTag(const FGameplayTag& Test) const = 0;
virtual bool HasGameplayTag(const FNativeGameplayTag& Test) const = 0;
virtual const FGameplayTagContainer& GetTags() const = 0;
```
* **Specifiers:** Pure virtual C++ interface methods
* **Parameters:** `Test` — Gameplay tag to test.
* **Returns:** Whether the tag is present, or a const reference to all item tags.
* **Behavior:** The interface leaves tag matching semantics to its implementation. `ALimenItemBase` uses its stored tag container and supports both tag argument types.

### Mesh accessors
```cpp
virtual UStaticMeshComponent* GetStaticMesh() const = 0;
virtual USkeletalMeshComponent* GetSkeletalMesh() const = 0;
virtual UMeshComponent* GetMesh() const = 0;
template<typename T> T* GetMesh() const;
template<typename T> T* GetItemImage() const;
```
* **Specifiers:** Three pure virtual methods and C++ templates
* **Parameters:** `T` — Mesh component subclass or texture subclass.
* **Returns:** Available mesh component or texture cast to the requested type; null when absent or incompatible.
* **Behavior:** The templates call the corresponding non-template virtual accessor and apply `Cast`. Compile-time assertions require `T` derive from `UMeshComponent` or `UTexture` as appropriate.

### Actor and pickup lifecycle
```cpp
virtual bool IsDropped() const = 0;
virtual AActor* GetActor() = 0;
virtual void PickUp(AController* InController, APawn* InPawn) = 0;
virtual void Drop(AController* InController, APawn* InPawn) = 0;
template<typename T> T* GetActor();
```
* **Specifiers:** Four pure virtual methods and a C++ template
* **Parameters:** `InController`, `InPawn` — Pickup/drop participant context; `T` — Actor subclass.
* **Returns:** Dropped state, implementing actor, or typed actor pointer; pickup/drop return nothing.
* **Behavior:** The typed actor helper casts `GetActor()` and returns null for a mismatch; its compile-time assertion requires an `AActor` subclass. Pickup and drop side effects are defined by the implementer. `ALimenItemBase` requires authority and updates pickup state/delegates.

## Lifecycle & Usage Notes

Implement this interface on an actor or other suitable UObject and return the actual implementing actor from `GetActor()`. Generic inventory stores `TScriptInterface<ILimenInventoryItem>` values and may spawn actor copies for quantities greater than one; the grid inventory also requires a matching `FGridItemDefinition`. The interface itself does not declare replication, ownership or thread-safety rules.

## Related
* [Inventory](limen-interaction-system-inventory.md)
* [Grid Inventory](limen-interaction-system-grid-inventory.md)
* [ALimenItemBase](limen-interaction-api-alimen-item-base.md)
* [ILimenInventory](limen-interaction-api-ilimen-inventory.md)