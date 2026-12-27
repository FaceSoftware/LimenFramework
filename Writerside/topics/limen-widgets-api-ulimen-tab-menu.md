# ULimenTabMenu

 | |
 :--- | :--- |
 **Module** | `LimenWidgets` |
 **Header** | `#include "UMG/LimenTabMenu.h"` |
 **Inherits** | `UWidget` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenTabMenu` creates a row of `ULimenButton` controls and a Slate widget switcher for tab content. Each `FTabData` describes a button class, label, content class, and lookup ID. The menu owns the dynamically created button/content UObjects through strong references and coordinates selected styles, activation, and keyboard navigation.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `OnButtonClicked` | `FTabButtonClicked` | — | `BlueprintAssignable` | Broadcasts the clicked tab's ID. |
 `OnButtonSelected` | `ULimenButton::FButtonDelegate` | — | `BlueprintAssignable` | Forwards button selection notifications from child buttons. |
 `OnButtonUnselected` | `ULimenButton::FButtonDelegate` | — | `BlueprintAssignable` | Forwards button unselection notifications from child buttons. |
 `Tabs` | `TArray<FTabData>` | Empty by default | `EditAnywhere` | Configured tab descriptors built each time Slate is rebuilt. |

## Functions

### `ReleaseSlateResources` and `BeginDestroy`
```cpp
virtual void ReleaseSlateResources(bool bReleaseChildren) override;
virtual void BeginDestroy() override;
```
* **Specifiers:** Public UMG/UObject lifecycle overrides
* **Behavior:** `ReleaseSlateResources` calls the parent and resets the switcher, button container, and tab instance records. `BeginDestroy` empties the instance records and calls the parent.

### `AddTab`
```cpp
UWidget* AddTab(const FTabData& TabData, int32 Index = -1);
template<typename T> T* AddTab(const FTabData& TabData, int32 Index = -1);
```
* **Specifiers:** Non-template overload is `UFUNCTION(BlueprintCallable)`; typed template is C++ only and statically requires `T` to derive from `UWidget`.
* **Parameters:** `Index` selects a position in `Tabs` when valid; otherwise the descriptor is appended.
* **Returns:** Created tab content, not the button; null before Slate construction, if no content class is configured, or if no button class is configured. The typed overload casts the result and may return null if the type does not match.
* **Behavior:** Inserts the descriptor in `Tabs`, then calls the internal builder when Slate containers exist. Runtime insertion computes the corresponding live-tab index (ignoring configured entries without button classes) and inserts the new button/content record at that index. Before Slate construction it stores the descriptor and returns null; rebuilding later creates it.

### `GetTabWidget`
```cpp
UWidget* GetTabWidget(FName TabId) const;
template<typename T> T* GetTabWidget(FName TabId) const;
```
* **Specifiers:** Non-template overload is `UFUNCTION(BlueprintCallable)`; typed template is C++ only and statically requires `T` to derive from `UWidget`.
* **Parameters:** `TabId` matches the ID stored in `FTabData`.
* **Returns:** Associated content widget, or null when no instance record matches. Typed overload casts the result and may return null for a type mismatch.

### `ClearTabs`
```cpp
void ClearTabs();
```
* **Specifiers:** Public C++ only
* **Behavior:** Clears button slots when the button container exists, removes each valid content widget from the switcher when the switcher exists, empties runtime records, and resets the active-content weak pointer. The configured `Tabs` array is not cleared; a later rebuild recreates its entries.

### `RebuildWidget`
```cpp
virtual TSharedRef<SWidget> RebuildWidget() override;
```
* **Specifiers:** Protected UMG override
* **Behavior:** Creates a horizontal button container and switcher, rebuilds every entry in `Tabs`, activates the first content widget that can be activated, sets up navigation, and returns a vertical box with the button row above the content area.

### `ButtonClicked`
```cpp
UFUNCTION() virtual void ButtonClicked(ULimenButton* Button);
```
* **Specifiers:** Protected reflected handler
* **Parameters:** Child button that raised the click.
* **Behavior:** Finds its runtime record; if absent it returns. If the record has content different from the active widget, it activates that entry. It then broadcasts `OnButtonClicked` with the record's ID, even if the entry has no content widget.

### `ButtonSelected` and `ButtonUnselected`
```cpp
void ButtonSelected(ULimenButton* Button);
void ButtonUnselected(ULimenButton* Button);
```
* **Specifiers:** Private `UFUNCTION` handlers
* **Behavior:** Broadcast the corresponding tab-menu delegate with the child button pointer. `AddTab_Internal` registers both handlers on the child buttons, and `ULimenButton` forwards its Slate selection state changes to those dynamic delegates.

### Internal construction and activation
```cpp
UWidget* AddTab_Internal(const FTabData& TabData, int32 Index);
bool SetActiveTab_Internal(int32 Index);
void SetFirstActiveTab_Internal();
void SetupTabNavigation();
```
* **Specifiers:** Private C++ helpers
* **Behavior:** `AddTab_Internal` requires a button class, creates and wires its button, optionally creates a content widget, inserts the button at the requested live index, stores strong references plus the ID, and activates the first content if none is active. `SetActiveTab_Internal` returns false for invalid indices or missing content; otherwise switches content, updates all selected states, and sets each button's down-navigation target. `SetFirstActiveTab_Internal` activates the first valid content. `SetupTabNavigation` stops up/next navigation, links adjacent buttons left/right, and points down-navigation from each button to its content; after setting these rules it assigns left-wrap from the first button to the last and right-wrap from the last to the first.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `OnButtonClicked` | `FTabButtonClicked(const FName& ButtonId)` | After a registered child button click is matched to its tab record; occurs even when that record has no content. |
 `OnButtonSelected` | `ULimenButton::FButtonDelegate(ULimenButton* Button)` | When a child button's wired Slate selection-change callback reports selection. |
 `OnButtonUnselected` | `ULimenButton::FButtonDelegate(ULimenButton* Button)` | When a child button's wired Slate selection-change callback reports unselection. |

## Lifecycle & Usage Notes

`AddTab` may be called before construction: it stores the descriptor and returns null until a rebuild creates its Slate widgets. `ClearTabs` checks its Slate containers and skips invalid content references, but it clears only live runtime data, not the configured `Tabs` array; a later rebuild recreates the configured entries. A missing `TabButtonClass` prevents a live tab from being created, while a missing `TabMenuClass` leaves a button without content. Duplicate IDs are not rejected and `GetTabWidget` returns the first matching runtime record.

## Related
* [FTabData](limen-widgets-api-ftab-data.md)
* [ULimenButton](limen-widgets-api-ulimen-button.md)
* [Buttons and Tabs](limen-widgets-system-buttons-and-tabs.md)
* [Quick Start: Buttons and Tabs](limen-widgets-quickstart-buttons-and-tabs.md)