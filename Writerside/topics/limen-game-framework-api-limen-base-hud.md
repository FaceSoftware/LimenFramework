# ALimenBaseHUD

 | |
 :--- | :--- |
 **Module** | `LimenGameFramework` |
 **Header** | `#include "HUD/LimenBaseHUD.h"` |
 **Inherits** | `AHUD` |
 **Reflection** | `UCLASS(Abstract, Blueprintable)` |

## Purpose & Role

`ALimenBaseHUD` provides a base widget-management layer for game HUDs. It tracks weak references to HUD widgets, exposes an active widget and a separate current gameplay widget, provides show/hide and creation helpers for HUD and menu widgets, and offers virtual hooks for a project HUD to construct and initialize its widgets. The HUD is configured to tick while paused so it can continue to service pause-menu UI. Subclass it to create the project's widgets and override `InitializeWidgets`, `HudInitialized`, or visibility policy as appropriate.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `ActiveWidget` | `TWeakObjectPtr<ULimenWidget>` | Unset | Protected, C++ only | Weak pointer to the widget currently treated as active by the visibility helpers. It is assigned only when `ShowWidget_Internal` successfully shows a widget; `HideWidget_Internal` resets it only after successfully hiding that same widget, while `HideActiveWidget` deliberately preserves it. |
| `bAreWidgetsInitialized` | `uint8` bitfield | `false` | Private, C++ only | Set to true by `UpdateWidgets` after `InitializeWidgets`; the base implementation does not otherwise consult it. |
| `bForceHideHud` | `uint8` bitfield | `false` | Private, C++ only | Blocks `CanSwitchWidgetVisibility` while true. |
| `WidgetList` | `TSet<TWeakObjectPtr<ULimenWidget>>` | Empty | Private, C++ only | Weak references to widgets registered through the creation helpers. |
| `CurrentGameplayWidget` | `TWeakObjectPtr<ULimenWidget>` | Unset | Private, C++ only | Weak reference to the widget selected by `ShowGameplayWidget`; distinct from `ActiveWidget`. |

`DECLARE_WIDGET_ACCESSORS(Type, WidgetVarName)` is a header macro, not a reflected type. It generates inline `Show<WidgetVarName>`, `Hide<WidgetVarName>`, `Is<WidgetVarName>Visible`, and typed `Get<WidgetVarName>` helpers; the getter statically requires a widget derived from `ULimenWidget`.

## Functions

### `ALimenBaseHUD`

```cpp
ALimenBaseHUD();
```
* **Specifiers:** C++ constructor.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Enables ticking while paused, initializes the widget-initialized flag to false, enables tickable-when-paused behavior, and clears the forced-hide flag.

### `ShowHUD`

```cpp
virtual void ShowHUD() override;
```
* **Specifiers:** C++ override.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Routes the engine's show-HUD request to `ShowActiveWidget`.

### `HideHUD`

```cpp
virtual void HideHUD();
```
* **Specifiers:** C++ virtual.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Routes the hide request to `HideActiveWidget`.

### `ForceHUDState`

```cpp
void ForceHUDState(const bool bForce);
```
* **Specifiers:** C++ only.
* **Parameters:** `bForce` — true to block widget visibility changes; false to allow them again.
* **Returns:** None.
* **Behavior:** Assigns `bForceHideHud`; it does not itself hide a widget or show one when cleared.

### `ShowActiveWidget`

```cpp
void ShowActiveWidget();
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** If `ActiveWidget` is valid, passes it to `ShowWidget_Internal`; otherwise does nothing.

### `HideActiveWidget`

```cpp
void HideActiveWidget();
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** If `ActiveWidget` is valid and visibility changes are allowed, calls `HideWidget()` when the widget is showing. It deliberately does not clear `ActiveWidget`, so a later `ShowActiveWidget` can show that same widget again.

### `UpdateWidgets`

```cpp
void UpdateWidgets(APlayerController* PlayerController, APawn* Pawn);
```
* **Specifiers:** C++ only.
* **Parameters:** `PlayerController` — controller associated with the refreshed HUD; `Pawn` — pawn associated with that controller.
* **Returns:** None.
* **Behavior:** Calls `DestroyWidgets`, then `InitializeWidgets`, sets the initialized flag, and calls `HudInitialized(PlayerController)`. The base implementation does not use `Pawn` directly; subclasses can use it through their own construction hooks or overrides.

### `ShowGameplayWidget`

```cpp
void ShowGameplayWidget(ULimenWidget* GameplayWidget);
```
* **Specifiers:** C++ only.
* **Parameters:** `GameplayWidget` — widget to make the current gameplay widget; null requests `HideCurrentGameplayWidget`.
* **Returns:** None.
* **Behavior:** A null argument hides and clears the current widget. An argument identical to the current widget is ignored. Otherwise it hides and clears any existing current widget, stores the supplied widget, sets its owning player to `GetOwningPlayerController`, and calls `ShowWidget`. This path does not add the widget to `WidgetList` or update `ActiveWidget`.

### `HideCurrentGameplayWidget`

```cpp
void HideCurrentGameplayWidget();
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** If the current weak pointer is valid, calls `HideWidget` and resets the pointer regardless of the hide method's return value; otherwise it does nothing.

### `GetForcedHudState`

```cpp
bool GetForcedHudState() const;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** Current `bForceHideHud` value.
* **Behavior:** Reads the forced-visibility-block flag.

### `GetActiveWidget`

```cpp
virtual ULimenWidget* GetActiveWidget() const;
```
* **Specifiers:** C++ virtual.
* **Parameters:** None.
* **Returns:** Resolved active widget or `nullptr` if its weak reference is invalid.
* **Behavior:** Resolves `ActiveWidget`.

### `GetWidgetList`

```cpp
virtual TArray<ULimenWidget*> GetWidgetList() const;
```
* **Specifiers:** C++ virtual.
* **Parameters:** None.
* **Returns:** New array containing the resolved widget pointers from the weak set; expired entries can appear as null pointers.
* **Behavior:** Reserves capacity equal to the weak set size and copies each resolved pointer.

### `GetWidgetListRef`

```cpp
virtual const TSet<TWeakObjectPtr<ULimenWidget>>& GetWidgetListRef() const;
```
* **Specifiers:** C++ virtual.
* **Parameters:** None.
* **Returns:** Const reference to the internal weak-reference set.
* **Behavior:** Exposes the tracked set without making a copy; callers must not retain the reference beyond the HUD's lifetime.

### `GetCurrentGameplayWidget<T>`

```cpp
template<typename T = ULimenWidget>
T* GetCurrentGameplayWidget() const;
```
* **Specifiers:** C++ template; compile-time requirement that `T` derives from `ULimenWidget`.
* **Parameters:** None.
* **Returns:** Cast of the resolved current gameplay widget, or `nullptr` when it is invalid or does not cast to `T`.
* **Behavior:** Casts `CurrentGameplayWidget.Get()` to the requested type.

### `EndPlay`

```cpp
virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
```
* **Specifiers:** C++ override, protected.
* **Parameters:** `EndPlayReason` — engine end-play reason forwarded to the superclass.
* **Returns:** None.
* **Behavior:** Calls `DestroyWidgets` before the superclass. The base cleanup removes tracked, still-valid widgets from their parents, clears the tracked set, and resets both active-widget weak references.

### `DestroyWidgets`

```cpp
virtual void DestroyWidgets();
```
* **Specifiers:** C++ virtual, protected.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Iterates a copy of the tracked weak-reference set and removes each still-valid widget from its parent, then empties `WidgetList` and resets `ActiveWidget` and `CurrentGameplayWidget`. Derived classes that retain widgets with strong pointers should release those pointers in their override and call `Super::DestroyWidgets()`.

### `InitializeWidgets`

```cpp
virtual void InitializeWidgets();
```
* **Specifiers:** C++ virtual, protected.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Empty construction hook in the base implementation.

### `HudInitialized`

```cpp
virtual void HudInitialized(APlayerController* PlayerController);
```
* **Specifiers:** C++ virtual, protected.
* **Parameters:** `PlayerController` — controller associated with the refreshed HUD.
* **Returns:** None.
* **Behavior:** Empty post-initialization hook called by `UpdateWidgets` after `InitializeWidgets` and setting the initialized flag.

### `CanSwitchWidgetVisibility`

```cpp
virtual bool CanSwitchWidgetVisibility(UWidget* InWidget) const;
```
* **Specifiers:** C++ virtual, protected.
* **Parameters:** `InWidget` — widget whose visibility is to change.
* **Returns:** True only when the widget is valid, the world is not tearing down, and forced hiding is disabled.
* **Behavior:** Enforces the base widget-visibility policy; subclasses can extend or replace it.

### `ShowWidget_Internal`

```cpp
void ShowWidget_Internal(ULimenWidget* Widget);
```
* **Specifiers:** C++ only, protected.
* **Parameters:** `Widget` — widget to show.
* **Returns:** None.
* **Behavior:** Returns if visibility is disallowed. If the widget is not already showing and `ShowWidget()` succeeds, stores it as `ActiveWidget`.

### `HideWidget_Internal`

```cpp
void HideWidget_Internal(ULimenWidget* Widget);
```
* **Specifiers:** C++ only, protected.
* **Parameters:** `Widget` — widget to hide.
* **Returns:** None.
* **Behavior:** Returns if visibility is disallowed. If the widget is showing and `HideWidget()` succeeds, resets `ActiveWidget` only when that reference points to the same widget.

### `AddWidgetToList`

```cpp
virtual void AddWidgetToList(ULimenWidget* InWidget);
```
* **Specifiers:** C++ virtual, protected.
* **Parameters:** `InWidget` — widget to track.
* **Returns:** None.
* **Behavior:** Wraps the pointer in a weak reference; invalid widgets are ignored and valid ones are added to `WidgetList`.

### `RemoveWidgetFromList`

```cpp
virtual void RemoveWidgetFromList(ULimenWidget* InWidget);
```
* **Specifiers:** C++ virtual, protected.
* **Parameters:** `InWidget` — widget to remove from tracking.
* **Returns:** None.
* **Behavior:** Removes the matching weak reference from `WidgetList`.

### `CreateHudWidget<T>`

```cpp
template<typename T>
T* CreateHudWidget(UClass* InWidgetClass);
```
* **Specifiers:** C++ template; `T` must derive from `ULimenBaseHudWidget`.
* **Parameters:** `InWidgetClass` — widget class to instantiate.
* **Returns:** Created widget or `nullptr` when the class is null.
* **Behavior:** Creates the widget for the owning player controller, binds that controller to the widget, registers it in the weak widget set, and returns it.

### `CreateHudWidgetStrongPtr<T>` (class)

```cpp
template<typename T>
TStrongObjectPtr<T> CreateHudWidgetStrongPtr(UClass* InWidgetClass);
```
* **Specifiers:** C++ template; `T` must derive from `ULimenBaseHudWidget`.
* **Parameters:** `InWidgetClass` — widget class to instantiate.
* **Returns:** Strong object pointer wrapping the result of `CreateHudWidget<T>`.
* **Behavior:** Creates/tracks the widget through the raw-pointer helper and wraps the result in `TStrongObjectPtr`.

### `CreateHudWidgetStrongPtr<T>` (soft class)

```cpp
template<typename T>
TStrongObjectPtr<T> CreateHudWidgetStrongPtr(const TSoftClassPtr<T>& InWidgetClass);
```
* **Specifiers:** C++ template; `T` must derive from `ULimenBaseHudWidget`.
* **Parameters:** `InWidgetClass` — soft widget class reference.
* **Returns:** Strong pointer to the created widget, or an empty strong pointer if loading/creation yields no widget.
* **Behavior:** Synchronously loads the class, passes it to the raw-pointer creation helper, then strongly holds the result.

### `CreateMenuWidget<T>`

```cpp
template<typename T>
T* CreateMenuWidget(UClass* InWidgetClass);
```
* **Specifiers:** C++ template; `T` must derive from `ULimenMenuWidget`.
* **Parameters:** `InWidgetClass` — menu widget class to instantiate.
* **Returns:** Created widget or `nullptr` when the class is null.
* **Behavior:** Creates the widget for the owning player controller, binds that controller, registers it in the tracked set, and returns it.

### `CreateMenuWidgetStrongPtr<T>` (class)

```cpp
template<typename T>
TStrongObjectPtr<T> CreateMenuWidgetStrongPtr(UClass* InWidgetClass);
```
* **Specifiers:** C++ template; `T` must derive from `ULimenMenuWidget`.
* **Parameters:** `InWidgetClass` — menu widget class to instantiate.
* **Returns:** Strong pointer wrapping the created widget, or empty when no widget was created.
* **Behavior:** Creates/tracks the menu widget and wraps the pointer in `TStrongObjectPtr`.

### `CreateMenuWidgetStrongPtr<T>` (soft class)

```cpp
template<typename T>
TStrongObjectPtr<T> CreateMenuWidgetStrongPtr(const TSoftClassPtr<T>& InWidgetClass);
```
* **Specifiers:** C++ template; `T` must derive from `ULimenMenuWidget`.
* **Parameters:** `InWidgetClass` — soft menu widget class reference.
* **Returns:** Strong pointer to the created widget, or empty if no widget is created.
* **Behavior:** Synchronously loads the class, creates and tracks the menu widget, and holds it strongly.

### `CleanupWidget<T>` (raw pointer)

```cpp
template<typename T>
void CleanupWidget(T* InWidget);
```
* **Specifiers:** C++ template; `T` must derive from `ULimenWidget`.
* **Parameters:** `InWidget` — widget to clean up.
* **Returns:** None.
* **Behavior:** If non-null, removes the widget from tracking and calls `RemoveFromParent`.

### `CleanupWidget<T>` (strong pointer)

```cpp
template<typename T>
void CleanupWidget(TStrongObjectPtr<T>& InWidget);
```
* **Specifiers:** C++ template; `T` must derive from `ULimenWidget`.
* **Parameters:** `InWidget` — strong pointer to clean up and reset.
* **Returns:** None.
* **Behavior:** Cleans up the pointed widget using the raw-pointer overload and resets the strong pointer.

## Delegates & Events

This class declares no delegates. The header macro `DECLARE_WIDGET_ACCESSORS` generates per-widget inline convenience accessors; it does not broadcast events.

## Lifecycle & Usage Notes

The player controller calls `UpdateWidgets` when the HUD or pawn/player state is refreshed. Override `InitializeWidgets` to construct widgets, then use `HudInitialized` for post-creation setup. Creation helpers require widget classes derived from the matching Limen widget base and bind the owning player before tracking. The tracking set is weak, so use the strong-pointer helpers when the HUD needs explicit strong ownership. `DestroyWidgets` removes tracked widgets from their parent and clears its weak tracking state; subclasses that retain strong pointers should release them before calling the base cleanup. `CurrentGameplayWidget` and `ActiveWidget` serve separate roles: the gameplay-widget setter does not register with the tracked set or use the active-widget helpers. This base class is abstract, so the game mode's `HUDClass` must be set to a concrete subclass.

## Related
* [HUD Widgets System](limen-game-framework-system-hud-widgets.md)
* [Quick Start: HUD Widgets](limen-game-framework-quickstart-hud-widgets.md)
* [Module Overview](limen-game-framework-overview.md)