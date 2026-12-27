# LimenSaveSystem

 | |
 :--- | :--- |
 **Plugin** | `LimenCore` |
 **Module** | `LimenSaveSystem` |
 **Type** | `Runtime` |
 **Loading Phase** | `Default` |
 **Public Dependencies** | `Core`, `CoreUObject`, `Engine`, `DeveloperSettings`, `UMG`, `LimenWidgets` |
 **Private Dependencies** | `Slate`, `SlateCore`, `LimenWidgets` |

## Overview

`LimenSaveSystem` is a small layer over Unreal's `USaveGame` slot API. It provides three building blocks:

- **Record capture and restore.** An interface and two record structs that turn the `SaveGame` properties of an actor or object into bytes, and apply them back.
- **Slot persistence.** A game instance subsystem that writes and reads a `ULimenSaveData` to a named slot, synchronously or asynchronously.
- **Save indicator.** An optional widget, chosen in Project Settings, that is shown while an asynchronous save runs.

<warning>
<p>The module does not save the world for you. It never iterates actors, never calls <code>ShouldSaveData()</code> or <code>ShouldLoadData()</code>, never respawns actors, and has no autosave. Your game code collects the objects, adds them to a <code>ULimenSaveData</code>, and applies the loaded records.</p>
</warning>

The module class, `FLimenSaveSystemModule`, has empty `StartupModule()` and `ShutdownModule()` implementations. The module declares no Gameplay Tags, console commands, or replicated state. Its only log category, `LogLimenSaveSubsystem`, is private to the subsystem's source file and reports a save widget that could not be created.

## Choosing a System

 Need | System |
 :--- | :--- |
 Turn actor or object state into save records and apply them back | [Object and Actor Serialization](limen-save-system-system-object-serialization.md) |
 Write a save object to a slot, read it back, and follow the progress | [Slot Persistence](limen-save-system-system-slot-persistence.md) |
 Show an on-screen indicator while the game saves | [Save Indicator](limen-save-system-system-save-indicator.md) |

A typical save uses the first two in order: capture records into a `ULimenSaveData`, then hand it to `ULimenSaveSubsystem`. The indicator is driven by the subsystem and needs no code.

## Systems

- [Object and Actor Serialization](limen-save-system-system-object-serialization.md) — `ILimenSaveObjectInterface`, `ULimenSaveData`, `FActorSaveData`, `FObjectSaveData`
- [Slot Persistence](limen-save-system-system-slot-persistence.md) — `ULimenSaveSubsystem`
- [Save Indicator](limen-save-system-system-save-indicator.md) — `ULimenSaveWidget`, `ULimenSaveSystemDeveloperSettings`

## Quick Start

- [Object and Actor Serialization](limen-save-system-quickstart-object-serialization.md)
- [Slot Persistence](limen-save-system-quickstart-slot-persistence.md)
- [Save Indicator](limen-save-system-quickstart-save-indicator.md)

## Public Types

 Type | Kind | Header | API Reference |
 :--- | :--- | :--- | :--- |
 `ILimenSaveObjectInterface` / `ULimenSaveObjectInterface` | C++ interface | `Interfaces/LimenSaveObjectInterface.h` | [ILimenSaveObjectInterface](limen-save-system-api-ilimen-save-object-interface.md) / [ULimenSaveObjectInterface](limen-save-system-api-ulimen-save-object-interface.md) |
 `ULimenSaveData` | `USaveGame` subclass | `SaveGames/LimenSaveData.h` | [ULimenSaveData](limen-save-system-api-ulimen-save-data.md) |
 `FActorSaveData` | Struct | `SaveGames/LimenSaveData.h` | [FActorSaveData](limen-save-system-api-f-actor-save-data.md) |
 `FObjectSaveData` | Struct | `SaveGames/LimenSaveData.h` | [FObjectSaveData](limen-save-system-api-f-object-save-data.md) |
 `ULimenSaveSubsystem` | `UGameInstanceSubsystem` | `Subsystems/LimenSaveSubsystem.h` | [ULimenSaveSubsystem](limen-save-system-api-ulimen-save-subsystem.md) |
 `ESaveState` | Enum | `Subsystems/LimenSaveSubsystem.h` | [ESaveState](limen-save-system-api-e-save-state.md) |
 `FLimenSerialization` | Plain C++ helper | `Subsystems/LimenSaveSubsystem.h` | [FLimenSerialization](limen-save-system-api-f-limen-serialization.md) |
 `ULimenSaveWidget` | Widget (`ULimenWidget` subclass) | `Widgets/LimenSaveWidget.h` | [ULimenSaveWidget](limen-save-system-api-ulimen-save-widget.md) |
 `ULimenSaveSystemDeveloperSettings` | Developer settings | `DeveloperSettings/LimenSaveSystemDeveloperSettings.h` | [ULimenSaveSystemDeveloperSettings](limen-save-system-api-ulimen-save-system-developer-settings.md) |
 `FLimenSaveSystemModule` | Module interface | `LimenSaveSystem.h` | [FLimenSaveSystemModule](limen-save-system-api-flimen-save-system-module.md) |

## Consuming the Module

```csharp
PublicDependencyModuleNames.AddRange(new string[]
{
    "Core", "CoreUObject", "Engine",
    "LimenSaveSystem"
});
```

If you subclass `ULimenSaveWidget` in C++, also add `"UMG"` and `"LimenWidgets"`.

`LimenSaveSystem.Build.cs` lists `LimenWidgets` as both a public and a private dependency. The public entry is the one that matters, because `Widgets/LimenSaveWidget.h` includes a `LimenWidgets` header.
