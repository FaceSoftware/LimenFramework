# Input Mapping Contexts

 | |
 :--- | :--- |
 **Module** | `LimenKeyBindSettings` |
 **Entry Point** | `ULimenKeyBindSubsystem` (registry), `ULimenInputBindingsLocalPlayerSubsystem` (applier) |
 **Dependencies** | `Engine`, `EnhancedInput`, `DeveloperSettings`, `LimenModularSettings`, `LimenCore` |

## Overview & Problem Solved

Enhanced Input needs someone to add the right Input Mapping Context when a local player gets a controller or possesses a pawn. Rebinding also needs a mapping that can be changed without editing the asset on disk.

This system does both. You map controller and pawn classes to mapping contexts in Project Settings. Each local player gets its own copy of those contexts, and the copy that matches the current class is added to Enhanced Input automatically.

Use it when contexts depend only on the controller class and the pawn class. Contexts that depend on game state, such as a vehicle turret mode or an open menu, still have to be added by your own code.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ULimenKeyBindDeveloperSettings`](limen-key-bind-settings-api-ulimen-key-bind-developer-settings.md) | Holds `PlayerMappingContexts` and `PawnMappingContexts`. |
 [`ULimenKeyBindSubsystem`](limen-key-bind-settings-api-ulimen-key-bind-subsystem.md) | Local player subsystem. Owns the runtime copies and answers lookups by class or action. |
 [`ULimenInputBindingsLocalPlayerSubsystem`](limen-key-bind-settings-api-ulimen-input-bindings-local-player-subsystem.md) | Local player subsystem. Adds and removes the copies in `UEnhancedInputLocalPlayerSubsystem`. |
 `UInputMappingContext` | Engine asset. The source that is copied. |

The two subsystems are separate. The registry knows nothing about possession. The applier holds no mapping data and asks the registry for it each time.

### Lookup API

| Function | Behavior |
| :--- | :--- |
| `GetPlayerInputMappingContext<T>()`, `GetPlayerInputMappingContext(...)` | Takes a template type, a controller instance, or a controller class. Returns the context of the most derived configured class, or `nullptr`. |
| `GetPawnInputMappingContext<T>()`, `GetPawnInputMappingContext(...)` | The same for pawns. |
| `GetInputMappingByAction(Action)` | Returns the first runtime context that maps `Action`, or `nullptr` for a missing or null action. |
| `FindActionKeyMappingByAction(Action)` | Returns a mutable pointer to the first mapping of `Action`, or `nullptr` for a missing or null action. |
| `GetActionKeyMappingByAction(Action)` | Returns a mutable reference to the first mapping of `Action`. A miss raises an `ensure` and returns an empty placeholder mapping. |
| `SetActionKeyMappingByAction(Action, Mapping)` | Replaces the first mapping of `Action`. Returns `false` for a null action, a `Mapping.Action` that differs from `Action`, or an unmapped action. |

Contexts are searched in creation order: all controller entries first, then all pawn entries.

The placeholder is reset on every miss, so writes to it reach no context and are lost. `ULimenKeyBindDeveloperSettings::GetAllInputMappingContexts()` returns the configured soft references, pawn entries first, without loading them.

`SetActionKeyMappingByAction` only writes the live mapping. It does not rebuild Enhanced Input mappings, broadcast `OnKeyBindUpdate`, update the matching [key-bind setting](limen-key-bind-settings-system-key-bindings.md), or save anything.

## Lifecycle & Data Flow

### Initialization

1. `ULimenKeyBindSubsystem::ShouldCreateSubsystem` returns `false` if the base class refuses. Otherwise it returns `bUseSubsystem`.
2. `Initialize` reads the developer settings class default object.
3. For every entry in `PlayerMappingContexts`, then in `PawnMappingContexts`:
    1. The context asset is loaded with `LoadSynchronous()`. If that fails, an error naming the asset and the class is logged, and the entry is skipped.
    2. A transient copy is created with `NewObject`, using the asset as the template and the subsystem as the outer.
    3. A strong reference goes into `MappingContexts`, and a weak reference goes into the class-keyed map.
4. `Super::Initialize` runs last, so the copies exist before the settings are built.

<!-- TODO: verify that the NewObject template copy also duplicates the instanced triggers and modifiers; if it does not, runtime changes to them modify the source asset -->

### Runtime Execution

1. The engine calls `PlayerControllerChanged` on `ULimenInputBindingsLocalPlayerSubsystem`.
2. If the new controller is null or differs from the previous one, the subsystem unbinds from the previous controller's `OnPossessedPawnChanged` and removes the controller context it had added. With a null controller it also removes the current pawn's context.
3. Setup continues only if the new controller, the Enhanced Input subsystem, and the key-bind subsystem all exist.
4. If the controller class has a context, it is added with priority `1` and remembered. A deferred rebuild is requested for each of its mappings, and `InputBindUpdated` is bound to `OnKeyBindUpdate` once.
5. If the controller differs from the previous one, `PossessedPawnChanged` is bound to its `OnPossessedPawnChanged` delegate, then called once for the current pawn.
6. On each pawn change, `NewPawnNotify` removes the previous pawn's context, adds the new pawn's context with priority `0`, requests rebuilds, binds `OnKeyBindUpdate` if needed, and remembers the pawn.

The controller context has the higher priority, so it wins when both contexts use the same key and the winning action consumes input.

`InputBindUpdated` ignores its argument. It calls `RequestRebuildControlMappings` with `RebuildWithFlush`, not forced immediately, without notifying user settings, and without ignoring keys that are already held.

<!-- TODO: verify that OnPossessedPawnChanged fires on network clients for this engine version -->

### Manual Control

`AddPawnMappingContext()` and `RemovePawnMappingContext()` add or remove the context for the pawn the local player's controller currently has. They do nothing if there is no controller, subsystem, or matching context. A later possession change applies the normal rules again.

### Teardown

`ULimenKeyBindSubsystem::Deinitialize` calls the parent, then releases the strong references. The applier removes contexts and unbinds the pawn delegate only when the controller changes. It has no `Deinitialize` override.

## Decoupling & Extension Points

* **Choose contexts per class:** Add entries to the two maps. A child class without its own entry inherits the nearest parent's context.
* **Disable the system:** Set `bUseSubsystem` to `false`. The applier is still created but finds no registry and does nothing.
* **React to rebinds:** Bind to `ULimenKeyBindSubsystem::OnKeyBindUpdate`, a native C++ multicast delegate.
* **Priorities:** `PawnMappingContextPriority` and `PlayerControllerMappingContextPriority` are protected members with no setter or config. A subclass of the applier is not a safe way to change them, because the engine creates every non-abstract local player subsystem class, so both the base and the subclass would run.

## Limitations & Edge Cases

<warning>

Use `FindActionKeyMappingByAction` when the action may be unmapped. `GetActionKeyMappingByAction` reports a miss only through an `ensure`, which by default reports once per session, and still returns a reference.

</warning>

* **Failed entries:** A skipped entry is not registered. A child class can then silently receive a parent class's context.
* **Destroyed pawns:** The previous pawn's context is found through a weak pointer. If that pointer is no longer valid, its context stays applied.
* **Several keys per action:** The per-action functions only reach the first mapping of an action.
* **Same asset twice:** An asset configured for two classes produces two independent copies. Changing one does not change the other.
* **Stored references:** Key-bind settings keep pointers into the copied mapping arrays. Do not call `MapKey` or `UnmapKey` on a runtime copy, because resizing the array invalidates those pointers.
* **Loading cost:** Contexts are loaded synchronously during initialization. Class keys are also loaded synchronously during lookups.
* **Networking:** The system works per local player and contains no replication code.

## Related
* [Quick Start: Input Mapping Contexts](limen-key-bind-settings-quickstart-mapping-contexts.md)
* [Key Bindings](limen-key-bind-settings-system-key-bindings.md)
* [Module Overview](limen-key-bind-settings-overview.md)
