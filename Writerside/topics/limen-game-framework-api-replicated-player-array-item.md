# FReplicatedPlayerArrayItem

 | |
 :--- | :--- |
 **Module** | `LimenGameFramework` |
 **Header** | `#include "GameState/LimenGameStateBase.h"` |
 **Inherits** | `FFastArraySerializerItem` |
 **Reflection** | `USTRUCT()` |

## Purpose & Role

`FReplicatedPlayerArrayItem` is one entry in the fast-array representation of the game state's player registry. It carries a weak reference to an `APlayerState` and defines identity comparisons used to detect duplicate entries and find a player during removal. It is not normally constructed or replicated independently; `FReplicatedPlayerArray` serializes its entries as part of `ALimenGameStateBase`.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `PlayerState` | `TWeakObjectPtr<APlayerState>` | Null | `UPROPERTY()` | Weak reference to the player state represented by this array entry. It does not keep the player state alive. |

## Functions

### `FReplicatedPlayerArrayItem`

```cpp
FReplicatedPlayerArrayItem() = default;
explicit FReplicatedPlayerArrayItem(APlayerState* InPlayerState);
```
* **Specifiers:** C++ constructors.
* **Parameters:** `InPlayerState` — player state to store in the weak reference.
* **Returns:** None.
* **Behavior:** The default constructor creates an empty entry; the explicit constructor assigns `InPlayerState` to `PlayerState`.

### `operator==` (array item)

```cpp
bool operator==(const FReplicatedPlayerArrayItem& Other) const;
```
* **Specifiers:** C++ operator.
* **Parameters:** `Other` — another registry entry.
* **Returns:** `true` when the two weak references compare as the same player-state identity.
* **Behavior:** Compares `Other.PlayerState` with this entry's `PlayerState`.

### `operator==` (player state)

```cpp
bool operator==(const APlayerState* Test) const;
```
* **Specifiers:** C++ operator.
* **Parameters:** `Test` — player-state pointer to compare with the resolved weak pointer.
* **Returns:** `true` when `PlayerState.Get()` equals `Test`.
* **Behavior:** Performs identity comparison; an expired weak reference resolves to null.

## Lifecycle & Usage Notes

The owning replicated fast array holds these structs. Their player-state references are weak, so consumers should resolve and validate the pointer when using it. Equality is pointer identity, not a comparison of player-state fields.

## Related
* [Player Registry System](limen-game-framework-system-player-registry.md)
* [Quick Start: Player Registry](limen-game-framework-quickstart-player-registry.md)
* [`FReplicatedPlayerArray` API](limen-game-framework-api-replicated-player-array.md)
* [`ALimenGameStateBase` API](limen-game-framework-api-limen-game-state-base.md)