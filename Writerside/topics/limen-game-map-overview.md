# LimenGameMap

 | |
 :--- | :--- |
 **Plugin** | `LimenCore` |
 **Module** | `LimenGameMap` |
 **Type** | `Runtime` |
 **Loading Phase** | `Default` |
 **Public Dependencies** | `Core`, `CoreUObject`, `Engine` |
 **Private Dependencies** | `Slate`, `SlateCore`, `RenderCore`, `RHI` |

## Overview

`LimenGameMap` provides a live, top-down minimap image of the area around an actor. It contains one gameplay type, `ULimenMinimapComponent`, which attaches an orthographic scene capture to its owner, renders base color into a render target, and creates a dynamic material that displays that target.

The module produces the image only. It has no map widget, markers or icons, fog of war, or world-map data. You display the material in your own UI.

<warning>
<p><code>ULimenMinimapComponent</code> is marked as work in progress in its header: it may be broken or partially implemented. It logs a notice saying so each time it initializes.</p>
</warning>

The module class, `FLimenGameMapModule`, has empty `StartupModule()` and `ShutdownModule()` implementations. The module declares no subsystems, developer settings, Gameplay Tags, or console commands, and it depends on no other Limen module. Its only log category, `LogLimenMinimap`, is private to the component's `.cpp` file.

## Systems

- [Minimap](limen-game-map-system-minimap.md) — `ULimenMinimapComponent`

## Quick Start

- [Minimap](limen-game-map-quickstart-minimap.md)

## API Reference

The public API types are documented here:

 Type | Kind | Header |
 :--- | :--- | :--- |
 [`ULimenMinimapComponent`](limen-game-map-api-ulimen-minimap-component.md) | Actor component | `Components/LimenMinimapComponent.h` |
 [`FLimenGameMapModule`](limen-game-map-api-flimen-game-map-module.md) | Module interface | `LimenGameMap.h` |

## Consuming the Module

```csharp
PublicDependencyModuleNames.AddRange(new string[]
{
    "Core", "CoreUObject", "Engine",
    "LimenGameMap"
});
```

`Core`, `CoreUObject`, and `Engine` are public dependencies, which covers the types used by the public headers.

The component's clip plane also needs the project's global clip plane setting (`r.AllowGlobalClipPlane`). See the [Quick Start](limen-game-map-quickstart-minimap.md).

## Automation Tests

`Private/Tests/LimenMinimapTests.cpp` is compiled when `WITH_DEV_AUTOMATION_TESTS` is set.

 Test | Covers |
 :--- | :--- |
 `Limen.GameMap.Minimap.CaptureLifecycle` | Capture configuration, attachment, registration, and root offset; the clip plane following the owner on tick; the no-material case; release on uninitialize; and re-creation on reinitialize. |
 `Limen.GameMap.Minimap.UninitializedCollection` | A component that was never initialized can be garbage collected. |
 `LimenIntegration.Rendered.Minimap.Output` | Renders a cube into a 64x64 target and checks that it appears in the pixels. Needs a real RHI and reports an error with `-NullRHI`. |
 `LimenIntegration.RenderPerformance.Minimap.CaptureScaling` | Logs CPU and GPU timings for batches of 8 captures at 64, 256, and 512 pixels. Performance filter, needs a real RHI. |
