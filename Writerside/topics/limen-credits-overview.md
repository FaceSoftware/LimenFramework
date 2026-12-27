# LimenCredits

| |
:--- | :--- |
**Plugin** | `LimenCore` (Limen Core 1.0, beta, engine association 5.3) |
**Module** | `LimenCredits` |
**Type** | `Runtime` |
**Loading Phase** | `Default` |

## Overview

`LimenCredits` stores the content of a game's credits in the project configuration and returns it to C++ or Blueprint. It contributes:

* A struct, `FCreditSection`, that holds one heading and the list of entries under it.
* A developer settings class, `ULimenCreditsDeveloperSettings`, shown under **Project Settings > Game > Limen Credits**, that holds the array of sections and exposes it through the static `GetCredits()` function. It is declared with `Config=Limen, DefaultConfig`, so the sections are stored in the project's `Config/DefaultLimen.ini`.

The module is a data source only. It contains no credits widget, scrolling logic, subsystem, component, delegate, or Gameplay Tag. Presenting the credits is the responsibility of the code that reads them.

The module class, `FLimenCreditsModule`, has empty `StartupModule()` and `ShutdownModule()` implementations.

## Dependencies

From `LimenCredits.Build.cs`:

Visibility | Modules |
:--- | :--- |
Public | `Core`, `DeveloperSettings` |
Private | `CoreUObject`, `Engine`, `Slate`, `SlateCore` |

The module does not depend on any other Limen module. `Slate` and `SlateCore` are listed, but none of the module's source files use them.

## Systems

System | Purpose | Guides |
:--- | :--- | :--- |
Credits Data | Defines the credit sections in configuration and returns them to the caller. | [Architecture](limen-credits-system-credits-data.md), [Quick Start](limen-credits-quickstart-credits-data.md) |

## Public Types

Type | Header | System |
:--- | :--- | :--- |
[`FLimenCreditsModule`](limen-credits-api-flimen-credits-module.md) | `LimenCredits.h` | Module entry point |
[`FCreditSection`](limen-credits-api-fcredit-section.md) | `Developer/LimenCreditsDeveloperSettings.h` | Credits Data |
[`ULimenCreditsDeveloperSettings`](limen-credits-api-ulimen-credits-developer-settings.md) | `Developer/LimenCreditsDeveloperSettings.h` | Credits Data |
