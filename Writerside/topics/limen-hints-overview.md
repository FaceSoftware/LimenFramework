# LimenHints

 | |
 :--- | :--- |
 **Plugin** | `LimenCore` |
 **Module** | `LimenHints` |
 **Type** | `Runtime` |
 **Loading Phase** | `Default` |

## Overview

`LimenHints` displays gameplay hints: a title and a body shown in a UMG widget. A hint is a `UObject` that you subclass in C++ to supply its text and its show and dismiss rules. You can drive a hint yourself, let a level-placed manager own a set of hints, or place a trigger volume that shows one hint when a local player walks into it.

The module has no Project Settings, Data Assets, Gameplay Tags, console commands, or log category of its own. It does not replicate anything. Its only log message is a `LogTemp` warning from a hint trigger with an invalid hint class.

## Dependencies

Taken from `LimenHints.Build.cs`:

 Visibility | Modules |
 :--- | :--- |
 Public | `Core`, `LimenCore`, `LimenWidgets`, `LimenTriggers` |
 Private | `CoreUObject`, `Engine`, `Slate`, `SlateCore`, `UMG`, `DeveloperSettings` |

`UMG` is a private dependency, but the public widget type is a user widget. A module that uses `ULimenHintWidget` should list `UMG` itself.

## Systems

 System | What it does | Start here |
 :--- | :--- | :--- |
 [Hint Lifecycle](limen-hints-system-hint-lifecycle.md) | The hint object and its widget: initialize, enable, show, hide, dismiss. | [Quick Start](limen-hints-quickstart-hint-lifecycle.md) |
 [Hint Manager](limen-hints-system-hint-manager.md) | A gameplay manager actor that creates a configured set of hints and enables or disables them together. | [Quick Start](limen-hints-quickstart-hint-manager.md) |
 [Hint Triggers](limen-hints-system-hint-triggers.md) | A trigger actor that owns one hint and enables it when a locally controlled player pawn overlaps. | [Quick Start](limen-hints-quickstart-hint-triggers.md) |

The manager and the trigger are independent. Both use the hint lifecycle, but a trigger's hint is not registered with any manager. Both remove their hint widgets when they leave play.

## Public Types

 Type | Header | Role |
 :--- | :--- | :--- |
 [`ULimenHint`](limen-hints-api-u-limen-hint.md) | `Objects/LimenHint.h` | Abstract, Blueprintable base class of a hint. |
 [`FHintDelegate`](limen-hints-api-f-hint-delegate.md) | `Objects/LimenHint.h` | Native multicast delegate with no parameters, used by `OnHintDismissed`. |
 [`ULimenHintWidget`](limen-hints-api-u-limen-hint-widget.md) | `UMG/LimenHintWidget.h` | Widget base class that holds the title and body. |
 [`ALimenHintsManager`](limen-hints-api-a-limen-hints-manager.md) | `GameplayManagers/LimenHintsManager.h` | Owner of a managed set of hints. |
 [`ALimenHintTrigger`](limen-hints-api-a-limen-hint-trigger.md) | `Triggers/LimenHintTrigger.h` | Overlap trigger that shows one hint. |
 [`FLimenHintsModule`](limen-hints-api-f-limen-hints-module.md) | `LimenHints.h` | Module implementation. `StartupModule` and `ShutdownModule` are empty. |

## Automation Tests

The module contains two tests, compiled when `WITH_DEV_AUTOMATION_TESTS` is set:

 Test | What it checks |
 :--- | :--- |
 `Limen.Core.Hints.VisibilityAndDismissalEvents` | Repeated enable shows once, repeated disable or hide broadcasts one dismissal, and a permanent hide releases and removes the widget once. |
 `Limen.Core.Hints.MissingContextSafety` | A hint without a widget class or world creates no widget, requests no text, reports `HasEverBeenVisible()` as `false`, and does not crash. |

## Related Documentation

* [Saveable Hints](limen-game-saves-system-saveable-hints.md): saving of hint state, in `LimenGameSaves`.
* [Tutorial Messages](limen-game-settings-system-hints.md): the player setting for hints, in `LimenGameSettings`.
* [`ALimenGameplayManager`](limen-core-api-limen-gameplay-manager.md): the base class of the hint manager.
