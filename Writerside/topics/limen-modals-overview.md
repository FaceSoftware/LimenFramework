# LimenModals

 | |
 :--- | :--- |
 **Plugin** | `LimenCore` |
 **Module Type** | `Runtime` |
 **Loading Phase** | `Default` |
 **Public Dependencies** | `Core`, `Engine`, `DeveloperSettings`, `LimenWidgets` |
 **Private Dependencies** | `CoreUObject`, `Engine`, `Slate`, `SlateCore`, `UMG` |

## Overview

`LimenModals` displays modal dialog widgets chosen in project configuration. Gameplay and UI code supply a title and a body text, the module creates the configured widget, and the widget reports the user's answer through a delegate and hides itself.

The module provides:

* Three display requests: **confirmation**, **consent** and **timed**. Each one uses its own widget class from the settings.
* An abstract widget base, extendable in C++ or directly as a Widget Blueprint, that receives the texts and broadcasts the response.
* A per-game-instance subsystem for C++ callers. It is not created in a dedicated server process.
* Blueprint async nodes for confirmation and consent modals.

The module ships no concrete widget. You create one and assign it in the settings.

<note>
    <p>The module does not change the input mode, pause the game, queue requests or time out a timed modal. See <a href="limen-modals-system-modal-dialogs.md">the system page</a>.</p>
</note>

## Systems

* [Modal Dialogs](limen-modals-system-modal-dialogs.md): configuration, widget creation, parameter delivery, responses and async action lifetime.

## Quick Start

* [Modal Dialogs](limen-modals-quickstart-modal-dialogs.md): create a modal widget, register it, and show it from C++ or Blueprint.

## API Reference

 Type | Kind | Header | Summary |
 :--- | :--- | :--- | :--- |
 [`ULimenModalsSubsystem`](limen-modals-api-ulimen-modals-subsystem.md) | `UGameInstanceSubsystem` | `Subsystems/LimenModalsSubsystem.h` | C++ entry point for displaying configured modal widgets. |
 [`UConfirmationModalAsyncAction`](limen-modals-api-uconfirmation-modal-async-action.md) | `UBlueprintAsyncActionBase` | `Subsystems/LimenModalsSubsystem.h` | Blueprint async action for confirmation modals. |
 [`UConsentModalAsyncAction`](limen-modals-api-uconsent-modal-async-action.md) | `UBlueprintAsyncActionBase` | `Subsystems/LimenModalsSubsystem.h` | Blueprint async action for consent modals and their accepted/rejected result. |
 [`ULimenGenericModalWidget`](limen-modals-api-ulimen-generic-modal-widget.md) | Abstract `ULimenWidget` | `UMG/LimenGenericModalWidget.h` | Base class for modal widgets that receives content and broadcasts responses. |
 [`FModalParams`](limen-modals-api-fmodal-params.md) | `USTRUCT` | `UMG/LimenGenericModalWidget.h` | Title and content supplied to a modal widget. |
 [`ULimenModalsDeveloperSettings`](limen-modals-api-ulimen-modals-developer-settings.md) | `UDeveloperSettings` | `Developer/LimenModalsDeveloperSettings.h` | Soft widget-class configuration for each modal type. |
 [`FLimenModalsModule`](limen-modals-api-flimen-modals-module.md) | `IModuleInterface` | `LimenModals.h` | Module entry point; startup and shutdown do no work. |

## Automation Tests

The module contains two tests, compiled when `WITH_DEV_AUTOMATION_TESTS` is set.

 Test | Coverage |
 :--- | :--- |
 `Limen.Modals.NativeParamsAndResults` | Parameters reach the widget before the response; accepted and rejected values are preserved; a removed subscriber is not called. |
 `Limen.Modals.AsyncInvalidContext` | Async actions with no usable world, or a world without a game instance, never fire and release their subscribers and lifetime. |

Neither test covers the subsystem's display path, the settings or a successful async response.

<!-- TODO: verify the tests compile on engine 5.3 (the .uplugin EngineAssociation); they use EAutomationTestFlags_ApplicationContextMask, which may require a newer engine -->
