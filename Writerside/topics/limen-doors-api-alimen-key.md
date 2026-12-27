# ALimenKey

| | |
| :--- | :--- |
| **Module** | `LimenDoors` |
| **Header** | `#include "Keys/LimenKey.h"` |
| **Inherits** | `ALimenItemBase` |
| **Reflection** | `UCLASS()` |

## Purpose & Role

`ALimenKey` is an item actor that carries the `FName` required to operate a matching `ULimenLock`. Its only behavior is to expose that keyword through `GetKeyword`; player inventory lookup and presentation of the key are responsibilities of the door subclass that implements key resolution, not of this type.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `Keyword` | `FName` | `NAME_None` (default-initialized) | `EditAnywhere, BlueprintReadOnly, Category="Limen"` | Lock keyword carried by the item. It is editable on the actor but has no setter in this class. |

## Functions

### `GetKeyword`

```cpp
FName GetKeyword() const;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** The key's configured `Keyword`.
* **Behavior:** Returns the field unchanged; it does not inspect inventory, lock, or actor state.

## Lifecycle & Usage Notes

Configure the key's `Keyword` in the actor defaults or instance so it exactly matches the target lock's keyword. `ALimenLockDoor` consumes the returned value after its subclass's `GetKeyFromPlayer` resolves a key for the relevant lock.

## Related
* [Locks and Keys System](limen-doors-system-locks-and-keys.md)
* [Locks and Keys Quick Start](limen-doors-quickstart-locks-and-keys.md)
* [`ULimenLock` API](limen-doors-api-ulimen-lock.md)
* [`ALimenLockDoor` API](limen-doors-api-alimen-lock-door.md)