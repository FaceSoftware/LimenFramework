# Behavior Tree Nodes

 | |
 :--- | :--- |
 **Module** | `LimenGlobalRandomStream` |
 **Entry Point** | `UBTDecorator_RandomChance` and `UBTService_FindRandomLocation`, placed in a Behavior Tree asset |
 **Dependencies** | `Core`, `AIModule`, `Engine`, `NavigationSystem` |

## Overview & Problem Solved

This system adds two common pieces of random AI behavior as ready-made Behavior Tree nodes:

- **Random Chance** — a decorator that lets a branch run only some of the time.
- **Find Random Location** — a deprecated service that writes a roaming destination to the Blackboard, at least a minimum distance from an origin actor.

Use the decorator when a designer should be able to tune a chance gate in the Behavior Tree editor. For chance rolls outside AI, call the [Random Stream](limen-global-random-stream-system-random-stream.md) directly. For new roaming behavior, use an Environment Query System (EQS) query instead of the service.

<warning>
<p><code>UBTService_FindRandomLocation</code> is declared with <code>meta=(DeprecatedNode, DeprecationMessage="Use an EQS query instead.")</code>. It is documented here for existing trees.</p>
</warning>

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`UBTDecorator_RandomChance`](limen-global-random-stream-api-ubt-decorator-random-chance.md) | Draws from the shared stream and compares the value with a threshold. |
 [`UBTService_FindRandomLocation`](limen-global-random-stream-api-ubt-service-find-random-location.md) | Deprecated. Samples the default navigation data around an actor and writes a vector to the Blackboard. |

The two nodes are independent of each other. Only the decorator uses `ULimenGlobalRandomStreamSubsystem`. Neither class allocates node memory or creates node instances, so one template node serves every AI that runs the tree.

### Random Chance Properties

 Property | Type | Default | Description |
 :--- | :--- | :--- | :--- |
 `ChanceToSucceedBlackboardKey` | `FValueOrBBKey_Float` | Not set by the decorator | Threshold, as a fixed value or bound to a float Blackboard key. |
 `MinRandomValueRange` | `float` | `0` | Lower bound of the sampled value. |
 `MaxRandomValueRange` | `float` | `1` | Upper bound of the sampled value. |

 The threshold uses the same units as the range. With the default range of `0` to `1`, a threshold of `0.25` passes about 25 percent of the time. The constructor does not choose a threshold, so set one on every node you place.

### Find Random Location Properties

 Property | Type | Default | Description |
 :--- | :--- | :--- | :--- |
 `MaxAttempts` | `int32` | `16` | Maximum samples per tick. |
 `OutLocation` | `FBlackboardKeySelector` | None | Vector key that receives the location. No type filter is applied in the editor. |
 `SearchOrigin` | `FBlackboardKeySelector` | None | Object key that holds the origin actor. Filtered to `AActor`. |
 `MaxRadius` | `float` | `10000` | Sampling radius around the origin. |
 `MinRadius` | `float` | `5000` | Samples closer than this to the origin are rejected. |

 The distance check is a straight-line 3D distance, not a path length.

## Lifecycle & Data Flow

### 1. Initialization

- The decorator's constructor sets the node name to `Random Chance` and the sampling range to `0`–`1`.
- The service's constructor sets its defaults, adds the `AActor` filter to `SearchOrigin`, and, in editor builds, exposes the **Call Tick on Search Start** option.
- `OnSearchStart` on the service only calls `Super`. The base service uses it to run a tick during the search when **Call Tick on Search Start** is enabled.

### 2. Random Chance Evaluation

Each time the engine evaluates the decorator condition:

1. Calls `Super::CalculateRawConditionValue`. If that is `false`, returns `false` without drawing.
2. Reads the threshold with `ChanceToSucceedBlackboardKey.GetValue(Blackboard)`.
3. Draws `RandomFloatRange(MinRandomValueRange, MaxRandomValueRange)` from the shared stream.
4. Returns `Value <= Threshold`.

The result is not cached. Every evaluation that passes step 1 is a new roll and consumes one draw.

### 3. Find Random Location Tick

On each service tick:

1. Gets the `UNavigationSystemV1` for the world. Returns if there is none.
2. Gets the default navigation data without creating it. Returns if there is none.
3. Resolves `SearchOrigin` against the Blackboard asset. Returns if no key is selected.
4. Reads the object in that key with `Cast<AActor>`. Returns if it is null or not an actor, otherwise takes its location.
5. Up to `MaxAttempts` times, calls `GetRandomReachablePointInRadius(Origin, MaxRadius, Location)`. Failed queries are skipped. The loop stops at the first point at least `MinRadius` away.
6. If a point was accepted, writes it with `SetValueAsVector` to `OutLocation`. Otherwise the previous Blackboard value stays.

The service searches again on every tick, at the interval configured on the node. It does not check whether the previous destination has been reached.

### 4. Teardown

Neither node holds per-AI runtime state or overrides a cease-relevant or cleanup function.

## Decoupling & Extension Points

The nodes communicate through Blackboard keys and declare no delegates, interfaces, or `BlueprintNativeEvent` hooks. Both classes are exported, so you can subclass them in C++:

- Set the `protected` properties in a subclass constructor to define project-wide defaults. See the [Quick Start](limen-global-random-stream-quickstart-behavior-tree-nodes.md).
- Override `CalculateRawConditionValue` or `TickNode` to change the logic.

## Limitations & Edge Cases

### Find Random Location

- **Deprecated.** Prefer an EQS query for new work.
- **A missing origin is silent.** If the `SearchOrigin` key is empty or holds something that is not an actor, nothing is written and nothing is logged.
- **A Blackboard is required.** The Blackboard component is dereferenced without a null check.
- **Unreachable settings fail silently.** If `MinRadius` exceeds `MaxRadius`, or the connected navmesh is too small to offer a point beyond `MinRadius`, the key is not updated.
- **Default navigation data only.** The query does not select navigation data for the AI's agent size.
- **Not seeded by the module.** The point comes from the engine's navigation query, not from the shared stream.

<!-- TODO: verify which random source the engine's GetRandomReachablePointInRadius uses in the target version. -->

The header comment on `OnSearchStart` says it initializes Blackboard key handling. The implementation does not: `SearchOrigin` is resolved inside `TickNode`, and `OutLocation` is used by its selected key name.

### Random Chance

- Repeated tree searches evaluate the decorator many times, and each evaluation can give a different answer.
- The decorator overrides no tick or Blackboard observer function, so it does not request re-evaluation itself, for example when a bound threshold key changes.
- Because evaluation consumes draws, AI activity changes what other users of the shared stream receive after a given seed.

### Networking

The nodes do not replicate anything. Behavior Trees normally run on the server, and the results reach clients through your usual replication.

## Related
* [Quick Start: Behavior Tree Nodes](limen-global-random-stream-quickstart-behavior-tree-nodes.md)
* [`UBTDecorator_RandomChance` API Reference](limen-global-random-stream-api-ubt-decorator-random-chance.md)
* [`UBTService_FindRandomLocation` API Reference](limen-global-random-stream-api-ubt-service-find-random-location.md)
* [Random Stream](limen-global-random-stream-system-random-stream.md)
* [Module Overview](limen-global-random-stream-overview.md)
