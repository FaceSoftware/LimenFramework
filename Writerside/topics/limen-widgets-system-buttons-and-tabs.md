# Buttons and Tabs

 | |
 :--- | :--- |
 **Module** | `LimenWidgets` |
 **Entry Point** | `ULimenButton`, `ULimenTabMenu` |
 **Dependencies** | `UMG`, `Slate`, `SlateCore`, `InputCore` |

## Overview & Problem Solved

`ULimenButton` is a single `UWidget` that combines what usually takes a small Widget Blueprint: a button, a text label, an optional icon, a selected state with its own style, an identifier, and an optional material effect. `ULimenTabMenu` builds a row of these buttons above a content switcher from an array of `FTabData`.

Use them when you want data-driven buttons or tabs. Use the engine `UButton` if you need arbitrary child content, because `ULimenButton` is not a panel.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ULimenButton`](limen-widgets-api-ulimen-button.md) | UMG wrapper. Holds the designer properties and rebroadcasts Slate events as dynamic delegates. |
 [`SLimenButton`](limen-widgets-api-slimen-button.md) | Slate compound widget: an `SButton` with the label and icon overlaid on it. |
 [`ULimenTabMenu`](limen-widgets-api-ulimen-tab-menu.md) | Button row plus `SWidgetSwitcher` content area. |
 [`FTabData`](limen-widgets-api-ftab-data.md) | `Id`, `TabTitle`, `TabButtonClass`, `TabMenuClass`. |

### `ULimenButton` configuration

 Category | Properties |
 :--- | :--- |
 Button | `ButtonStyle`, `ButtonSelectedStyle`, `bIsFocusable` (`true`), `ButtonId` |
 Icon | `bUseIcon`, `bOnlyShowIconOnHoverOrSelected`, `IconBrush`, `IconMargin` |
 Text | `Text` (`"ButtonText"`), `TextHorizontalAlignment` (center), `TextVerticalAlignment` (center), `Font`, `TextColor` (white), `TextMargin`, `TextJustification` (center) |
 VFX | `bUseEffectOnHover`, `bUseEffectOnClick`, `TextureParameter`, `ToggleParameter`, `EffectMaterial`, `EffectDurationSeconds` |

The properties are `protected`, so set them in the designer or through the setters.

## Lifecycle & Data Flow

### Button

1. `RebuildWidget` creates an `SLimenButton` from the current properties.
2. `SLimenButton::Construct` creates the text block, the optional icon, an `SRetainerWidget` if either effect flag is set, and the `SButton`.
3. Slate events call `OnClicked`, `OnDoubleClicked`, `OnHovered`, and `OnUnhovered` on the `UObject`. These broadcast `OnButtonClickedEvent`, `OnButtonDoubleClickedEvent`, `OnButtonHoveredEvent`, and `OnButtonUnhoveredEvent` with the button as the argument.
4. When `SetButtonSelectedState` changes the state, the button broadcasts `OnButtonSelected` or `OnButtonUnselected`. A click does not select a standalone button by itself.
5. `ReleaseSlateResources` resets the Slate pointer. The selected state lives in the Slate widget, so a rebuilt button starts unselected.

### Runtime calls

 Function | Before Slate is built | After |
 :--- | :--- | :--- |
 `SetButtonText`, `SetButtonStyle`, `SetButtonNormalBrush`, `SetButtonFont` | Stored | Stored and applied |
 `SetIsFocusable` | Stored | Stored only; applies on the next rebuild |
 `SetButtonSelectedState` | **Ignored** | Swaps style and icon visibility, then broadcasts the selection delegate. No effect if the state is unchanged |
 `IsButtonSelected` | `false` | Current state |
 `GetButtonId` | `ButtonId` property | Identifier captured at construction |
 `GetButtonText` | **Fails `check`** | Current label text |

### Material effect

`StartEffect` requires an effect material on the retainer. It sets the scalar parameter named `ToggleParameter` to `1` and resets it to `0` after `EffectDurationSeconds` using an active timer. `TextureParameter` receives the rendered content of the label and icon.

### Tab menu

1. `RebuildWidget` creates the switcher and button row, then adds every entry in `Tabs`.
2. For each entry with a `TabButtonClass`, it creates the button, sets its title, and binds its events. If `TabMenuClass` is set, it also creates the content widget with `NewObject`. Entries without a button class are skipped.
3. The first tab that has content becomes active and its button selected. This broadcasts `OnButtonSelected` while the menu is being built.
4. Explicit gamepad/keyboard navigation rules are applied to the buttons. Left and right wrap between the first and last button.
5. On click, the tab is activated if its content is not already showing, then `OnButtonClicked(Id)` is broadcast.

`OnButtonSelected` and `OnButtonUnselected` pass the internal `ULimenButton`, not the tab `Id`. `FTabData::Id` is not copied into the button's `ButtonId`.

### Tab runtime API

 Function | Behavior |
 :--- | :--- |
 `AddTab(FTabData, Index)` | Inserts the data into `Tabs` at `Index`, or appends it when `Index` is invalid. If the Slate widget exists, creates the button and content at the matching position and reapplies navigation. Otherwise the next rebuild creates them. Returns the content widget, or `nullptr` if none was created. |
 `AddTab<T>(...)` | Same, cast to `T`. |
 `GetTabWidget(Id)` / `GetTabWidget<T>(Id)` | Returns the content widget, or `nullptr`. |
 `ClearTabs()` | Removes the live buttons and content. C++ only. Safe before the widget is built. Does not empty `Tabs`, so a rebuild restores the tabs. |

## Decoupling & Extension Points

* `FTabData` takes any `ULimenButton` subclass and any `UWidget` subclass, so the tab menu does not depend on your content types.
* `OnClicked`, `OnDoubleClicked`, `OnHovered`, and `OnUnhovered` are protected virtuals on `ULimenButton`.
* `ULimenTabMenu::ButtonClicked` is a protected virtual.
* `SLimenButton` can be used directly from Slate code. It also exposes pressed, released, focus, and drag-and-drop arguments that `ULimenButton` does not bind. `SLimenButton.h` declares a `TSharedPtr<SRetainerWidget>` member without declaring the type, so include `Slate/SRetainerWidget.h` first.

## Limitations & Edge Cases

<!-- BUG: ULimenTabMenu::SetupTabNavigation replaces the Down rule set by SetActiveTab_Internal with each button's own content, even when that content is not active. -->
* After a rebuild or `AddTab`, **Down** from each tab button targets that tab's own content, not the active content. The next tab activation points all buttons at the active content again.

<!-- BUG: ULimenButton::SetButtonStyle and SetButtonNormalBrush apply the normal style even while the button is selected. -->
* `SetButtonStyle` and `SetButtonNormalBrush` on a selected button show the normal style until the selection changes again.

* Selecting a button applies `ButtonSelectedStyle`, which is an engine default style unless you configure it. Tab buttons need it set.
* A tab added with `AddTab` is activated automatically only when no tab is active and the first live tab has content.
* `EffectMaterial` is a `TWeakObjectPtr`. Keep the material referenced elsewhere.

<!-- TODO: verify in-engine that UUserWidget tab content created with NewObject (not CreateWidget) is fully initialized, including owning player, BindWidget members, and NativeOnInitialized. -->

<!-- TODO: verify in-engine. The inner SButton handles mouse-down (and likely double-click) first, so SLimenButton::OnMouseButtonDown (click effect) and OnMouseButtonDoubleClick (OnButtonDoubleClickedEvent) may never be reached. -->

## Related

* [Quick Start: Buttons and Tabs](limen-widgets-quickstart-buttons-and-tabs.md)
* [Module Overview](limen-widgets-overview.md)
