# LimenWidgets

 | |
 :--- | :--- |
 **Plugin** | `LimenCore` |
 **Module** | `LimenWidgets` |
 **Type** | `Runtime` |
 **Loading Phase** | `Default` |
 **Public Dependencies** | `Core`, `InputCore`, `UMG`, `Slate`, `SlateCore` |
 **Private Dependencies** | `CoreUObject`, `Engine`, `MovieScene`, `LimenCore` |

## Overview

`LimenWidgets` is the UI toolkit of the `LimenCore` plugin. It contains two kinds of types:

* **`UUserWidget` base classes** (`ULimenWidget` and its subclasses) that add a show/hide state machine, optional visibility animations, viewport Z-ordering, and player controller / pawn binding to Blueprint widgets.
* **`UWidget` controls backed by Slate** (buttons, tab menu, slider, number pad, crosshair, labels, draggable content) that you place inside a widget tree.

The module class `FLimenWidgetsModule` implements `StartupModule()` and `ShutdownModule()` with empty bodies. The module registers no subsystem, settings object, or console command. You create and own every object it provides.

## Systems

 System | What it covers | Architecture | Quick Start |
 :--- | :--- | :--- | :--- |
 Widget Lifecycle | Show/hide state, animations, callbacks, Z-order | [System](limen-widgets-system-widget-lifecycle.md) | [Quick Start](limen-widgets-quickstart-widget-lifecycle.md) |
 Player-Bound Widgets | HUD and menu bases that follow a player controller and its pawn | [System](limen-widgets-system-player-bound-widgets.md) | [Quick Start](limen-widgets-quickstart-player-bound-widgets.md) |
 Buttons and Tabs | Styled button and tabbed content container | [System](limen-widgets-system-buttons-and-tabs.md) | [Quick Start](limen-widgets-quickstart-buttons-and-tabs.md) |
 Slider | Numeric slider with text entry, key repeat, colors, and blinking | [System](limen-widgets-system-slider.md) | [Quick Start](limen-widgets-quickstart-slider.md) |
 Choice and Code Entry | Gameplay choice screen and numeric keypad | [System](limen-widgets-system-choice-and-code-entry.md) | [Quick Start](limen-widgets-quickstart-choice-and-code-entry.md) |
 Display Widgets | Crosshair, text and widget labels, draggable content, empty scroll box placeholder | [System](limen-widgets-system-display-widgets.md) | [Quick Start](limen-widgets-quickstart-display-widgets.md) |

## Public Types

Each public class, struct, and enum has an individual API reference page.

 Type | Kind | Header | System | API Reference |
 :--- | :--- | :--- | :--- | :--- |
 `FLimenWidgetsModule` | Module class | `LimenWidgets.h` | Module | [API](limen-widgets-api-flimen-widgets-module.md) |
 `ULimenWidget` | Abstract `UUserWidget` | `Widgets/LimenWidget.h` | Widget Lifecycle | [API](limen-widgets-api-ulimen-widget.md) |
 `ULimenBaseHudWidget` | Abstract `UUserWidget` | `Widgets/LimenBaseHudWidget.h` | Player-Bound Widgets | [API](limen-widgets-api-ulimen-base-hud-widget.md) |
 `ULimenMenuWidget` | Abstract `UUserWidget` | `Widgets/LimenMenuWidget.h` | Player-Bound Widgets | [API](limen-widgets-api-ulimen-menu-widget.md) |
 `ULimenGameMenuWidget` | Abstract `UUserWidget` | `Widgets/LimenGameMenuWidget.h` | Player-Bound Widgets | [API](limen-widgets-api-ulimen-game-menu-widget.md) |
 `ULimenMenuWrapperWidget` | `UUserWidget` | `Widgets/LimenMenuWrapperWidget.h` | Player-Bound Widgets | [API](limen-widgets-api-ulimen-menu-wrapper-widget.md) |
 `ULimenButton` | `UWidget` | `UMG/Buttons/LimenButton.h` | Buttons and Tabs | [API](limen-widgets-api-ulimen-button.md) |
 `SLimenButton` | Slate widget | `Slate/SLimenButton.h` | Buttons and Tabs | [API](limen-widgets-api-slimen-button.md) |
 `FTabData` | Struct | `UMG/LimenTabMenu.h` | Buttons and Tabs | [API](limen-widgets-api-ftab-data.md) |
 `ULimenTabMenu` | `UWidget` | `UMG/LimenTabMenu.h` | Buttons and Tabs | [API](limen-widgets-api-ulimen-tab-menu.md) |
 `FValueColor` | Struct | `UMG/LimenSlider.h` | Slider | [API](limen-widgets-api-fvalue-color.md) |
 `ULimenSlider` | `UWidget` | `UMG/LimenSlider.h` | Slider | [API](limen-widgets-api-ulimen-slider.md) |
 `ELimenSliderOrientation` | Enum | `UMG/LimenSlider.h` | Slider | [API](limen-widgets-api-elimen-slider-orientation.md) |
 `ELimenSliderInput` | Enum | `UMG/LimenSlider.h` | Slider | [API](limen-widgets-api-elimen-slider-input.md) |
 `ELimenSliderInputMethod` | Enum | `UMG/LimenSlider.h` | Slider | [API](limen-widgets-api-elimen-slider-input-method.md) |
 `ELimenSliderDisplay` | Enum | `UMG/LimenSlider.h` | Slider | [API](limen-widgets-api-elimen-slider-display.md) |
 `SLimenSlider::EOrientation` | Nested enum | `Slate/SLimenSlider.h` | Slider | [API](limen-widgets-api-slimen-slider-eorientation.md) |
 `SLimenSlider::ELimenSliderInput` | Nested enum | `Slate/SLimenSlider.h` | Slider | [API](limen-widgets-api-slimen-slider-elimen-slider-input.md) |
 `SLimenSlider::ELimenSliderInputMethod` | Nested enum | `Slate/SLimenSlider.h` | Slider | [API](limen-widgets-api-slimen-slider-elimen-slider-input-method.md) |
 `SLimenSlider::ELimenSliderDisplay` | Nested enum | `Slate/SLimenSlider.h` | Slider | [API](limen-widgets-api-slimen-slider-elimen-slider-display.md) |
 `SLimenSlider::FValueColor` | Nested struct | `Slate/SLimenSlider.h` | Slider | [API](limen-widgets-api-slimen-slider-fvalue-color.md) |
 `SLimenSlider` | Slate widget | `Slate/SLimenSlider.h` | Slider | [API](limen-widgets-api-slimen-slider.md) |
 `SMouseDetector` | Slate widget | `Slate/SMouseDetector.h` | Slider, Display Widgets | [API](limen-widgets-api-smouse-detector.md) |
 `FGameplayChoiceData` | Struct | `Widgets/LimenChoiceWidget.h` | Choice and Code Entry | [API](limen-widgets-api-fgameplay-choice-data.md) |
 `FGameplayChoiceScreenData` | Struct | `Widgets/LimenChoiceWidget.h` | Choice and Code Entry | [API](limen-widgets-api-fgameplay-choice-screen-data.md) |
 `ULimenChoiceWidget` | `UUserWidget` | `Widgets/LimenChoiceWidget.h` | Choice and Code Entry | [API](limen-widgets-api-ulimen-choice-widget.md) |
 `ULimenNumberPad` | `UWidget` | `UMG/LimenNumberPad.h` | Choice and Code Entry | [API](limen-widgets-api-ulimen-number-pad.md) |
 `FCrosshairStyleParameters` | Struct | `UMG/LimenCrosshair.h` | Display Widgets | [API](limen-widgets-api-fcrosshair-style-parameters.md) |
 `SLimenCrosshair` | Slate widget | `UMG/LimenCrosshair.h` | Display Widgets | [API](limen-widgets-api-slimen-crosshair.md) |
 `ULimenCrosshair` | `UWidget` | `UMG/LimenCrosshair.h` | Display Widgets | [API](limen-widgets-api-ulimen-crosshair.md) |
 `ULimenTextLabel` | `UWidget` | `UMG/LimenTextLabel.h` | Display Widgets | [API](limen-widgets-api-ulimen-text-label.md) |
 `ULimenLabel` | `UWidget` | `UMG/LimenTextLabel.h` | Display Widgets | [API](limen-widgets-api-ulimen-label.md) |
 `ULimenDraggableWidget` | `UWidget` | `UMG/LimenDraggableWidget.h` | Display Widgets | [API](limen-widgets-api-ulimen-draggable-widget.md) |
 `EDraggableWidgetType` | Enum | `UMG/LimenDraggableWidget.h` | Display Widgets | [API](limen-widgets-api-edraggable-widget-type.md) |
 `ULimenCenteredScrollBox` | `UWidget` (builds an empty `SScrollBox`) | `UMG/LimenCenteredScrollBox.h` | Display Widgets | [API](limen-widgets-api-ulimen-centered-scroll-box.md) |

## Build Notes

* `LimenWidgets.Build.cs` adds the public definition `WITH_FMOD=1` when it finds `FMODStudio.uplugin` under the project or engine `Plugins` directory, and `WITH_FMOD=0` otherwise (including when the target has no project file). No source file in this module reads the macro.
* `LimenCore` is used privately, for logging in `ULimenWidget` and `SLimenSlider` and for rounding in `SLimenSlider`.
* `Engine` and `CoreUObject` are private dependencies, but public headers expose engine types such as `APlayerController`. List both in your own module when you use these headers.

<!-- TODO: verify minimum engine version. LimenCore.uplugin declares EngineAssociation 5.3, but ULimenWidget uses FWidgetAnimationHandle and FWidgetAnimationState, which appear to belong to a newer engine API. -->

## Automation Tests

`Private/Tests/LimenWidgetTests.cpp` is compiled when `WITH_DEV_AUTOMATION_TESTS` is set.

 Test | Covers |
 :--- | :--- |
 `Limen.Widgets.ChildVisibilityCallbacks` | Show/hide callbacks on a child widget and delegate cleanup on destruct |
 `Limen.Widgets.UnconstructedRemoval` | Show, hide, and removal of a child widget before Slate construction |
 `Limen.Widgets.HudPossessionCleanup` | HUD pawn tracking, controller rebinding, and unbinding on destruct |
 `Limen.Widgets.NumberPad.UnbuiltInput` | Keypad input handlers before Slate construction and after release |
