# ALimenHintsManager

 | |
 :--- | :--- |
 **Module** | `LimenHints` |
 **Header** | `#include "GameplayManagers/LimenHintsManager.h"` |
 **Inherits** | `ALimenGameplayManager` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ALimenHintsManager` is an actor that creates and retains a configured collection of `ULimenHint` objects. It synchronously loads the configured hint classes and widget class, initializes each hint, and provides a single enable/disable switch for the collection. It is the appropriate owner when a level needs a group of hints that are queried or controlled together.

The manager does not automatically initialize the configured hints in its constructor or override `BeginPlay`; its owner or calling code must call `InitializeHints` after configuration is available. `ALimenHintTrigger` is a separate alternative for a single hint activated by overlap.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `HintClasses` | `TArray<TSoftClassPtr<ULimenHint>>` | Empty | `EditAnywhere`, Category `Limen` | Soft classes instantiated and retained when `InitializeHints` runs. Every entry is expected to be set; the implementation checks this. |
 `Hints` | `TArray<TStrongObjectPtr<ULimenHint>>` | Empty | C++ member (protected) | Strong references to the hint instances created by this manager. Used by enable/disable and lookup. |
 `HintWidgetClass` | `TSoftClassPtr<ULimenHintWidget>` | Unset | `EditDefaultsOnly`, Category `Limen` | Soft widget class loaded and assigned to each managed hint during initialization. It must be set before initialization. |
 `bHintsEnabled` | `bool` | `false` | C++ member (protected) | Manager's enable state. The constructor sets it false; the enable/disable methods update it after operating on the current hint list. |

## Functions

### `ALimenHintsManager`
```cpp
ALimenHintsManager();
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Initializes `bHintsEnabled` to `false`.

### `EndPlay`
```cpp
virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
```
* **Specifiers:** `C++ only`, override
* **Parameters:**
  * `EndPlayReason` — End-play reason forwarded to `ALimenGameplayManager::EndPlay`.
* **Returns:** No value.
* **Behavior:** Calls the superclass implementation, calls `ReleaseWidget` on each managed hint to remove and release its widget, then empties the strong-reference array.

### `SetHintWidgetClass`
```cpp
void SetHintWidgetClass(const TSubclassOf<ULimenHintWidget>& InClass);
```
* **Specifiers:** `C++ only`
* **Parameters:**
  * `InClass` — Widget class to store for subsequent hint initialization.
* **Returns:** No value.
* **Behavior:** Assigns the configured widget class. It does not load it or update hints already initialized.

### `InitializeHints`
```cpp
void InitializeHints();
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Ensures the widget class is set, reserves space for the configured class count, and synchronously loads each hint class. It creates each hint with this manager as its outer, checks validity, and stores a strong reference. It then checks the widget class, synchronously loads it for each hint, assigns it, calls `Initialize`, and enables or disables it according to the current manager flag. The method does not clear previously created hints before appending, so calling it more than once adds another set and revisits all stored hints; already-created hint widgets are not replaced because `ULimenHint::Initialize` returns when a widget instance exists.

### `EnableHints`
```cpp
void EnableHints();
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Returns immediately if already enabled. Otherwise calls `Enable` on every currently stored hint and then marks the manager enabled. An empty hint list still results in an enabled manager state.

### `DisableHints`
```cpp
void DisableHints();
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Returns immediately if already disabled. Otherwise calls `Disable` on every currently stored hint and then marks the manager disabled.

### `AreHintsEnabled`
```cpp
bool AreHintsEnabled() const;
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** The manager's `bHintsEnabled` flag.
* **Behavior:** Reports the manager-level state; it does not inspect each hint or whether any hint widget is visible.

### `GetHint`
```cpp
template<typename HintClass>
HintClass* GetHint() const;
```
* **Specifiers:** `C++ only`; inline template
* **Parameters:** None.
* **Returns:** The first stored hint that can be cast to `HintClass`, or `nullptr` if none matches.
* **Behavior:** A compile-time assertion requires `HintClass` to derive from `ULimenHint`. The method iterates the strong-reference array in order and returns the first successful cast.

## Lifecycle & Usage Notes

Set `HintClasses` and `HintWidgetClass` before calling `InitializeHints`. The class references are soft references but initialization uses synchronous loads. Each hint is created with the manager as its outer and retained by a strong pointer. The configured hint class entries and widget class are checked by the implementation; missing assets can fail those checks. `InitializeHints` is explicit and should be called once after the manager's configuration is ready. During `EndPlay`, each retained hint's widget is released before the array is emptied.

## Related
* [Hint Manager](limen-hints-system-hint-manager.md)
* [Quick Start: Hint Manager](limen-hints-quickstart-hint-manager.md)
* [ULimenHint API](limen-hints-api-u-limen-hint.md)