# LimenLevels

| |
:--- | :--- |
**Plugin** | `LimenCore` (Limen Core 1.0, beta, engine association 5.3) |
**Module** | `LimenLevels` |
**Type** | `Runtime` |
**Loading Phase** | `Default` |

## Overview

`LimenLevels` keeps the list of a game's levels in the project configuration and travels between them. It contributes:

* A developer settings class, `ULimenLevelsDeveloperSettings`, shown under **Project Settings > Game > Limen - Levels**. It holds an initialization level, a main menu level, a game end level, and an ordered array of game levels.
* A game instance subsystem, `ULimenLevelManagerSubsystem`, that opens those levels (or any other level) offline or through a listen server travel, joins a server by address, and replays the last travel.
* An enum, `ELevelOpenContext`, that selects how a level is opened: `Local` or `Server`. Its `Connect` value cannot open a level and only logs a warning; use `ConnectToServer` to join a server.

<note>
<p>The subsystem is <b>disabled by default</b>. It is created only when <b>Use Subsystem</b> (<code>bUseSubsystem</code>) is enabled in the settings. The settings themselves can be read either way.</p>
</note>

The module contains no widgets, loading screens, components, or Gameplay Tags, and it reads and writes no save games. In non-editor builds the enabled subsystem does write the engine's default map setting; see [Level Travel](limen-levels-system-level-travel.md#initialization). The module declares one delegate type, `FLevelLoadedDelegate`, which nothing in the module binds or executes.

The module class, `FLimenLevelsModule`, has empty `StartupModule()` and `ShutdownModule()` implementations.

## Dependencies

From `LimenLevels.Build.cs`:

Visibility | Modules |
:--- | :--- |
Public | `Core`, `CoreUObject`, `DeveloperSettings`, `Engine` |
Private | `Slate`, `SlateCore` |

The module does not depend on any other Limen module. The modules required by its public headers are public dependencies. `Slate` and `SlateCore` are listed, but none of the module's source files use them.

## Systems

System | Purpose | Guides |
:--- | :--- | :--- |
Level Configuration | Stores the project's level list and answers lookups by role or index. | [Architecture](limen-levels-system-level-configuration.md), [Quick Start](limen-levels-quickstart-level-configuration.md) |
Level Travel | Opens configured or arbitrary levels offline or by server travel, joins servers, and replays the last travel. | [Architecture](limen-levels-system-level-travel.md), [Quick Start](limen-levels-quickstart-level-travel.md) |

## Public Types

Type | Header | System |
:--- | :--- | :--- |
[`ULimenLevelsDeveloperSettings`](limen-levels-api-ulimen-levels-developer-settings.md) | `Developer/LimenLevelsDeveloperSettings.h` | Level Configuration |
[`ULimenLevelManagerSubsystem`](limen-levels-api-ulimen-level-manager-subsystem.md) | `Subsystems/LimenLevelManagerSubsystem.h` | Level Travel |
[`ELevelOpenContext`](limen-levels-api-e-level-open-context.md) | `Subsystems/LimenLevelManagerSubsystem.h` | Level Travel |
[`FLevelLoadedDelegate`](limen-levels-api-f-level-loaded-delegate.md) | `Subsystems/LimenLevelManagerSubsystem.h` | Level Travel (declared, unused) |
[`FLimenLevelsModule`](limen-levels-api-flimen-levels-module.md) | `LimenLevels.h` | Module entry point |

## Related

* [LimenCore Plugin](limen-core-overview.md)
