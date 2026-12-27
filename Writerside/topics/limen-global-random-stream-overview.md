# LimenGlobalRandomStream

 | |
 :--- | :--- |
 **Plugin** | `LimenCore` |
 **Module** | `LimenGlobalRandomStream` |
 **Type** | `Runtime` |
 **Loading Phase** | `Default` |
 **Public Dependencies** | `Core`, `AIModule`, `CoreUObject`, `Engine` |
 **Private Dependencies** | `Slate`, `SlateCore`, `NavigationSystem` |

## Overview

`LimenGlobalRandomStream` puts one seedable `FRandomStream` behind an engine subsystem, so that gameplay code, Blueprints, and Behavior Trees can draw from the same sequence. Set the seed once and the same calls, made in the same order, produce the same results.

The module provides:

- An engine subsystem that owns the stream and offers single draws, bounded draws, filtered batches, and locked direct access to the stream.
- A Blueprint function library with a percentage roll, an array shuffle (C++ only), and a reachable navigation point picker.
- A Behavior Tree decorator that passes by chance, and a deprecated Behavior Tree service that writes a random navigation location to the Blackboard.

The stream is not replicated. Each process has its own stream and its own seed.

The module class, `FLimenGlobalRandomStreamModule`, has empty `StartupModule()` and `ShutdownModule()` implementations. The module declares no developer settings, Gameplay Tags, log categories, or console commands.

## Choosing a System

 Need | System |
 :--- | :--- |
 Seeded numbers, shuffles, or percentage rolls from C++ or Blueprint | [Random Stream](limen-global-random-stream-system-random-stream.md) |
 A chance gate inside a Behavior Tree, or maintenance of a tree that uses **Find Random Location** | [Behavior Tree Nodes](limen-global-random-stream-system-behavior-tree-nodes.md) |

<note>
<p>Only the <b>Random Chance</b> decorator draws from the shared stream. The <b>Find Random Location</b> service uses the navigation data's own point sampling, so seeding the stream does not make its locations reproducible.</p>
</note>

<warning>
<p><code>UBTService_FindRandomLocation</code> is marked deprecated in the source: <i>"Use an EQS query instead."</i> Do not add it to new Behavior Trees.</p>
</warning>

## Systems

- [Random Stream](limen-global-random-stream-system-random-stream.md) — `ULimenGlobalRandomStreamSubsystem`, `ULimenGlobalRandomStreamUtils`
- [Behavior Tree Nodes](limen-global-random-stream-system-behavior-tree-nodes.md) — `UBTDecorator_RandomChance`, `UBTService_FindRandomLocation`

## Quick Start

- [Random Stream](limen-global-random-stream-quickstart-random-stream.md)
- [Behavior Tree Nodes](limen-global-random-stream-quickstart-behavior-tree-nodes.md)

## API Reference

Each public class has a dedicated API page. The shared-pointer aliases are listed here because they are part of the subsystem's public header, but are not classes, structs, or interfaces.

 Type | Kind | Header |
 :--- | :--- | :--- |
 [`ULimenGlobalRandomStreamSubsystem`](limen-global-random-stream-api-ulimen-global-random-stream-subsystem.md) | Engine subsystem | `Subsystems/LimenGlobalRandomStreamSubsystem.h` |
 `FRandomStreamRef` | Type alias (`TSharedRef`, not thread-safe mode) | `Subsystems/LimenGlobalRandomStreamSubsystem.h` |
 `FRandomStreamPtr` | Type alias (`TSharedPtr`, not thread-safe mode) | `Subsystems/LimenGlobalRandomStreamSubsystem.h` |
 [`ULimenGlobalRandomStreamUtils`](limen-global-random-stream-api-ulimen-global-random-stream-utils.md) | Blueprint function library | `BlueprintLibraries/LimenGlobalRandomStreamUtils.h` |
 [`UBTDecorator_RandomChance`](limen-global-random-stream-api-ubt-decorator-random-chance.md) | Behavior Tree decorator | `BTDecorators/BTDecorator_RandomChance.h` |
 [`UBTService_FindRandomLocation`](limen-global-random-stream-api-ubt-service-find-random-location.md) | Behavior Tree service | `BTServices/BTService_FindRandomLocation.h` |
 [`FLimenGlobalRandomStreamModule`](limen-global-random-stream-api-flimen-global-random-stream-module.md) | Module interface | `LimenGlobalRandomStream.h` |

## Consuming the Module

```csharp
PublicDependencyModuleNames.AddRange(new string[]
{
    "Core", "CoreUObject", "Engine",
    "AIModule", "LimenGlobalRandomStream"
});
```

`NavigationSystem` is a private dependency. No public header of this module includes it, so add it yourself only if your own code uses navigation types.

<warning>
<p><code>BTDecorator_RandomChance.h</code> includes <code>BehaviorTree/ValueOrBBKey.h</code>. Epic's API reference lists this header from Unreal Engine 5.5, while <code>LimenCore.uplugin</code> declares <code>EngineAssociation</code> <code>5.3</code>. Expect to need 5.5 or later to compile this module.</p>
</warning>

<!-- TODO: verify the minimum engine version. FValueOrBBKey_Float appears to require UE 5.5+, but LimenCore.uplugin declares EngineAssociation 5.3. -->

## Automation Tests

`Private/Tests/LimenRandomStreamTests.cpp` is compiled when `WITH_DEV_AUTOMATION_TESTS` is set. The tests save the shared stream state through `WithLockedStream` before running and restore it afterwards. They cover the subsystem only, not the function library or the Behavior Tree nodes.

 Test | Covers |
 :--- | :--- |
 `Limen.GlobalRandomStream.ReproducibilityAndRanges` | Seeded draws match a reference `FRandomStream`, reversed bounds, and reseeding a unique batch. |
 `Limen.GlobalRandomStream.EmptyRequests` | Zero and negative counts, single-value ranges, and a filter that rejects everything. |
 `Limen.GlobalRandomStream.FilteredBatches` | Repeated batches, filters, partial results, bounded attempts on huge ranges, and oversized unique requests. |

Run them from the editor's automation window by filtering on `Limen.GlobalRandomStream`.
