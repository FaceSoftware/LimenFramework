# LimenSocialLinkIntegration

| |
:--- | :--- |
**Plugin** | `LimenCore` (Limen Core 1.0, beta, engine association 5.3) |
**Module** | `LimenSocialLinkIntegration` |
**Type** | `Runtime` |
**Loading Phase** | `Default` |

## Overview

`LimenSocialLinkIntegration` stores a game's social links (community server, website, store page, and so on) in the project configuration and returns them to C++ or Blueprint. It contributes:

* A struct, `FSocialLink`, that holds an identifier, an optional icon, a display text, and a URL.
* A developer settings class, `ULimenSocialLinkSettings`, shown under **Project Settings > Game > Limen - Social Link Integration**, that holds the array of links and exposes it through the static `GetSocialLink()` and `GetSocialLinks()` functions.

The module is a data source only. It contains no widget, subsystem, component, delegate, or Gameplay Tag, and it does not open URLs or load icons. Both are the responsibility of the code that reads the links.

The settings class is declared with `Config="Limen"` and `DefaultConfig`, so the links are stored in the project file `Config/DefaultLimen.ini`.

The module class, `FLimenSocialLinkIntegrationModule`, has empty `StartupModule()` and `ShutdownModule()` implementations.

## Dependencies

From `LimenSocialLinkIntegration.Build.cs`:

Visibility | Modules |
:--- | :--- |
Public | `Core`, `DeveloperSettings` |
Private | `CoreUObject`, `Engine`, `Slate`, `SlateCore` |

The module does not depend on any other Limen module. `Slate` and `SlateCore` are listed, but none of the module's source files use them.

## Systems

System | Purpose | Guides |
:--- | :--- | :--- |
Social Links | Defines the social links in configuration and returns them by identifier or as a list. | [Architecture](limen-social-link-integration-system-social-links.md), [Quick Start](limen-social-link-integration-quickstart-social-links.md) |

## API Reference

Type | Header | System |
:--- | :--- | :--- |
[`FLimenSocialLinkIntegrationModule`](limen-social-link-integration-api-flimen-social-link-integration-module.md) | `LimenSocialLinkIntegration.h` | Module entry point |
[`FSocialLink`](limen-social-link-integration-api-f-social-link.md) | `Developer/LimenSocialLinkSettings.h` | Social Links |
[`ULimenSocialLinkSettings`](limen-social-link-integration-api-ulimen-social-link-settings.md) | `Developer/LimenSocialLinkSettings.h` | Social Links |

## Automated Tests

`Private/Tests/LimenSocialLinkTests.cpp` defines one automation test, `Limen.Core.SocialLinks.LookupMissingAndEnumeration`, compiled when `WITH_DEV_AUTOMATION_TESTS` is set. It temporarily replaces the configured links, restores them afterwards, and checks that:

* A failed lookup returns `false` and leaves the output struct unchanged.
* Identifier matching ignores case, and the first duplicate wins.
* Changing a looked-up copy does not change the settings.
* Enumeration preserves order and duplicates.
* `NAME_None` does not match entries that have an identifier.

<!-- TODO: verify that the test compiles on engine 5.3 (the .uplugin EngineAssociation); it uses EAutomationTestFlags_ApplicationContextMask, which appears to be the spelling introduced in later engine versions -->
