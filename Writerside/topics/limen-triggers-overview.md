# LimenTriggers

 | |
 :--- | :--- |
 **Plugin** | `LimenCore` |
 **Module** | `LimenTriggers` |
 **Type** | `Runtime` |
 **Loading Phase** | `Default` |
 **Public Dependencies** | `Core`, `CoreUObject`, `Engine`, `LimenCore`, `LimenNotifications` |
 **Private Dependencies** | `Slate`, `SlateCore` |

## Overview

`LimenTriggers` is a runtime module in the [LimenCore](limen-core-overview.md) plugin that provides box-shaped trigger actors for levels. It has two parts:

* `ALimenTrigger`, an abstract actor built on [`ALimenGameplayActor`](limen-core-api-limen-gameplay-actor.md). It owns a box collision component and routes begin-overlap, end-overlap, and hit events to virtual functions.
* `ALimenNotificationTrigger`, a concrete trigger that queues a HUD notification when a player-controlled pawn enters it.

The module has no subsystem, developer settings, Gameplay Tags, or configuration entries. Each trigger actor is self-contained, and its lifetime is that of the actor in the world.

## Systems

* [Collision Triggers](limen-triggers-system-collision-triggers.md): the box volume, delegate binding and release, and the override points.
* [Notification Triggers](limen-triggers-system-notification-triggers.md): showing a notification on the entering player's HUD.

## Quick Start

* [Collision Triggers](limen-triggers-quickstart-collision-triggers.md): write your own trigger in C++.
* [Notification Triggers](limen-triggers-quickstart-notification-triggers.md): place a trigger that sends a message to the HUD.

## Public Types

 Type | Kind | Header |
 :--- | :--- | :--- |
 [`ALimenTrigger`](limen-triggers-api-a-limen-trigger.md) | `UCLASS(Abstract, NotBlueprintable)` actor | `Triggers/LimenTrigger.h` |
 [`ALimenNotificationTrigger`](limen-triggers-api-a-limen-notification-trigger.md) | `UCLASS(Blueprintable)` actor | `Triggers/LimenNotificationTrigger.h` |
 [`FLimenTriggersModule`](limen-triggers-api-f-limen-triggers-module.md) | Module interface (empty startup and shutdown) | `LimenTriggers.h` |

## Build Configuration

Every module that the public headers need is a public dependency, so their include paths are passed on to modules that depend on `LimenTriggers`. List a module in your own `.Build.cs` as well when your code uses it directly. Subclassing a trigger counts, because the subclass also inherits from classes in `Engine` and `LimenCore`.

 Public Header | Modules It Relies On |
:--- | :--- |
`Triggers/LimenTrigger.h` | `CoreUObject`, `Engine`, `LimenCore` |
`Triggers/LimenNotificationTrigger.h` | `CoreUObject`, `Engine`, `LimenCore`, `LimenNotifications` |

`Slate` and `SlateCore` are listed as private dependencies, but no source file in the module includes anything from them.

## Extended By

`ALimenHintTrigger` in the `LimenHints` module derives from `ALimenTrigger`. See [Hint Triggers](limen-hints-system-hint-triggers.md).

<!-- TODO: verify ALimenHintTrigger still derives from ALimenTrigger (LimenHints source, outside this module) -->

## Automated Tests

The module has one automation test, compiled when `WITH_DEV_AUTOMATION_TESTS` is set:

 Test | Covers |
 :--- | :--- |
 `Limen.Core.Triggers.DelegateLifecycleAndMissingHUD` | No overlap callback before `BeginPlay`; safe handling of a null actor, a non-pawn, an unpossessed pawn, a missing HUD, and a HUD without a notification component; exactly one notification for a qualifying overlap; end-overlap and hit dispatch; delegate release on destruction. |
