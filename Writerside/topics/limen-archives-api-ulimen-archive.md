# ULimenArchive

| |
| :--- | :--- |
| **Module** | `LimenArchives` |
| **Header** | `#include "Archives/LimenArchive.h"` |
| **Inherits** | `ULimenStorageItem` |
| **Reflection** | `UCLASS(Abstract)` |

## Purpose & Role

`ULimenArchive` is the data object for one readable archive entry. It stores ordered text paragraphs, optional presentation assets, and the player's read state. It is abstract, so create a concrete subclass (typically a Blueprint class) to provide an entry's content, then register an instance with `ULimenArchiveSubsystem`.

The class exposes paragraphs individually or as combined text, and it synchronously loads its optional image and display-widget class when requested. It does not create or show a widget itself. Its read-state delegate lets storage react when the entry is marked read.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `Paragraphs` | `TArray<FText>` | Empty array | `UPROPERTY(EditAnywhere)` | Ordered archive text returned by `GetParagraphs()` and concatenated on first `GetFullText()` call. |
| `ImageTexture` | `TSoftObjectPtr<UTexture>` | Unset | `UPROPERTY(EditAnywhere)` | Optional image asset. `GetImage()` synchronously loads this soft reference. |
| `DisplayWidgetClass` | `TSoftClassPtr<ULimenArchiveDisplayWidget>` | Unset | `UPROPERTY(EditAnywhere)` | Optional widget class associated with this entry. `GetDisplayWidgetClass()` synchronously loads it; this class does not instantiate the widget. |
| `bHasBeenRead` | `bool` | `false` | `UPROPERTY(SaveGame)` | Private persisted read flag returned by `HasBeenRead()`. |
| `FullArchiveText` | `TOptional<FText>` | Unset | C++ `mutable` member; not a `UPROPERTY` | Private lazy cache for combined paragraphs. Once generated, it is returned on subsequent calls without being recalculated. |

## Functions

### `ULimenArchive`
```cpp
ULimenArchive();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Initializes the archive as unread (`bHasBeenRead = false`).

### `HasBeenRead`
```cpp
bool HasBeenRead() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Archives")`
* **Parameters:** None.
* **Returns:** The current read flag.
* **Behavior:** Reads `bHasBeenRead` without changing state.

### `SetHasBeenRead`
```cpp
void SetHasBeenRead();
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Archives")`
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Sets the persisted read flag to `true` and broadcasts `OnArchiveRead` on every call; it does not check whether the flag was already true.

### `GetParagraphs`
```cpp
const TArray<FText>& GetParagraphs() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Archives")`
* **Parameters:** None.
* **Returns:** A const reference to the stored paragraphs, in display order.
* **Behavior:** Returns `Paragraphs` directly without copying or changing it.

### `GetFullText`
```cpp
const FText& GetFullText() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Archives")`
* **Parameters:** None.
* **Returns:** A const reference to cached combined text.
* **Behavior:** On first access, copies `Paragraphs` into a local array and, when that array is non-empty, appends an empty `FText`. It joins the resulting entries with `INVTEXT("\n\n")` and caches the result. Consequently, a non-empty paragraph list also has a trailing two-newline separator; an empty list produces empty text. Later calls return the cached value without recalculating it from `Paragraphs`.

### `GetImage`
```cpp
UTexture* GetImage() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Archives")`
* **Parameters:** None.
* **Returns:** The loaded texture, or `nullptr` when the soft reference has no loadable object.
* **Behavior:** Calls `LoadSynchronous()` on `ImageTexture` each time it is requested.

### `GetDisplayWidgetClass`
```cpp
TSubclassOf<ULimenArchiveDisplayWidget> GetDisplayWidgetClass() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Archives")`
* **Parameters:** None.
* **Returns:** The loaded widget subclass, or an unset class when the soft class reference cannot be loaded.
* **Behavior:** Calls `LoadSynchronous()` on `DisplayWidgetClass`; it does not construct a widget.

## Delegates & Events

| Name | Signature | When It Fires |
| :--- | :--- | :--- |
| `OnArchiveRead` (`FArchiveDelegate`) | `void()` | Synchronously broadcast by `SetHasBeenRead()` after setting `bHasBeenRead` to `true`. Repeated calls broadcast repeatedly. |

## Lifecycle & Usage Notes

- The archive is a `UObject`; its concrete instance is registered with the game-instance archive subsystem. The read flag is marked `SaveGame` for persistence through the storage path.
- Image and widget-class references are soft references but these getters load synchronously. Avoid invoking them at a point where synchronous asset loading would be undesirable.
- `GetFullText()` caches its first result, including the trailing separator generated for non-empty paragraph arrays, and does not invalidate that cache. Set up paragraph content before the first call if the contents may change during the object's lifetime.

## Related

* [Archive Collection System](limen-archives-system-archive-collection.md)
* [Archive Collection Quick Start](limen-archives-quickstart-archive-collection.md)
* [Module Overview](limen-archives-overview.md)