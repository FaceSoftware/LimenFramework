# Ability Component

| | |
| :--- | :--- |
| **Module** | `LimenAbilitySystem` |
| **Entry Point** | `ULimenAbilityComponent` (`UActorComponent`) |
| **Dependencies** | `Core`, `CoreUObject`, `Engine`, `NetCore`, `LimenCore`, `LimenStorage` |

<warning>
<p><code>ULimenAbilityComponent</code> is deprecated. Its header comment and <code>DeprecationMessage</code> metadata say to use Unreal's Gameplay Ability System instead. The declaration has no <code>UE_DEPRECATED</code> macro or <code>Deprecated</code> class specifier, so do not rely on a compiler warning to find usages.</p>
</warning>

## Overview & Problem Solved

Abilities and attributes are `UObject`s. Something has to create them, keep them referenced, give them an owner and a world, replicate them, and clean them up. `ULimenAbilityComponent` does all of that for one actor.

You configure the component with two lists of soft class references, `AbilityClasses` and `AttributeClasses`. When the component activates on the server, it loads those classes, creates one object per entry, initializes each object for the owning actor, and replicates the objects to clients.

Because it is deprecated, use it to maintain code that already depends on it. The built-in sprint ability also needs a `UCharacterMovementComponent` on the same actor. There is no per-ability revoke API: you can add entries, and you can destroy all abilities or all attributes at once.

## Architecture & Key Components

| Type | Role |
| :--- | :--- |
| [`ULimenAbilityComponent`](limen-ability-system-api-ulimen-ability-component.md) | Owns the instances, drives their lifecycle, and answers lookups. |
| [`FAbilityArray`](limen-ability-system-api-f-ability-array.md) / [`FAbilityArrayItem`](limen-ability-system-api-f-ability-array-item.md) | `FFastArraySerializer` container for ability pointers. |
| [`FAttributeArray`](limen-ability-system-api-f-attribute-array.md) / [`FAttributeArrayItem`](limen-ability-system-api-f-attribute-array-item.md) | `FFastArraySerializer` container for attribute pointers. |
| [`ULimenAbilityBase`](limen-ability-system-api-ulimen-ability-base.md) | Base class of every entry in the ability list. See [Abilities](limen-ability-system-system-abilities.md). |
| [`ULimenAttributeBase`](limen-ability-system-api-ulimen-attribute-base.md) | Base class of every entry in the attribute list. See [Attributes](limen-ability-system-system-attributes.md). |

The component's constructor sets these defaults:

* It does not tick. Abilities and attributes tick on their own.
* It replicates by default and uses the registered subobject list.
* `bAutoActivate` is `true`.
* The replicated `AuthAbilityCount` and `AuthAttributeCount` start at `-1`, so that a server count of zero still counts as a change.

The `DECLARE_STRUCT_OPS_TYPE_TRAITS` macro from [LimenCore replication](limen-core-system-replication.md) enables net delta serialization for both fast arrays.

### Public Interface

| Member | Behavior |
| :--- | :--- |
| `AddAbilityClass`, `AddAttributeClass` (and template forms) | Append a class to the configuration list. Nothing is created. A `null` class hits a `check`. |
| `AddAbility`, `AddAttribute` (and template forms) | Server only; return `nullptr` without authority. Append the class, create, initialize, and register the object, and add it to the replicated array. |
| `GetAbility`, `GetAttribute` | Return the first instance that is a child of the class and, if you pass a `DevelopmentName`, has that name. Return `nullptr` if none match. The `(class, name)` forms are `BlueprintCallable`. |
| `GetAbilities`, `GetAttributes` | Return a new array of every entry, in array order. Entries can be `nullptr`. |
| `IsReadyForGameplay` | `true` when both internal "loaded" flags are set. `BlueprintCallable`. |
| `OnAbilityComponentReady` | Single-cast native delegate, `void(ULimenAbilityComponent*)`. |
| `InitializeAbilityDependency<T>`, `InitializeAttributeDependency<T>` | Initialize the first matching instance early if it is not initialized yet. The owner is cast to `APawn`. |
| `DeactivateAllAbilities`, `DeactivateAllAttributes` | Server only. Shut down every instance but keep the objects. |
| `DestroyAllAbilities`, `DestroyAllAttributes` | Server only. Shut down and remove every instance. |

`AbilityClasses` and `AttributeClasses` are `protected` `EditDefaultsOnly` properties, so you can also fill them in a Blueprint's component defaults.

## Lifecycle & Data Flow

### 1. Initialization (server)

Because `bAutoActivate` is `true`, the engine calls `Activate(true)` while the actor initializes its components. For a component created at runtime, this happens when you register it. Both happen without a call from you, and for a placed or spawned actor, it happens **before `BeginPlay`**.

`Activate(bReset)` then runs these steps:

1. Calls `Super::Activate`.
2. Stops if the owner has no authority or the world is not a game world.
3. If `bReset` is `true`, destroys all abilities and attributes.
4. If abilities are not instantiated, creates them. It asserts that the ability array is empty, then for each class calls `LoadSynchronous()`, `NewObject` with the component as outer, and `AddReplicatedSubObject`, and marks the array item dirty. It records the count in `AuthAbilityCount`. A `null` entry is skipped with an `ensure`.
5. Does the same for attributes.
6. Calls `Initialize(Owner)` on every ability, then on every attribute.
7. Executes `OnAbilityComponentReady` if it is bound.

Two consequences follow from this order:

* Bind `OnAbilityComponentReady` **before** activation, for example in `AActor::PreInitializeComponents`. A binding made in `BeginPlay` misses the server call. If you cannot bind early, check `IsReadyForGameplay()` first.
* Abilities are initialized before attributes. Inside an ability's `Initialize`, you can find an attribute object, but the attribute is not initialized yet.

Calling `Activate(false)` again keeps the existing objects, initializes all of them again, and executes the delegate again. Initializing again resets active abilities, cooldowns, and attribute values. An attribute frozen with `FreezeAttribute` or by its freeze range keeps its value.

### 2. Initialization (client)

`Activate` returns early on clients. The client receives the arrays, the counts, and the objects through replication:

1. `OnRep_ServerAbilityCount` and `OnRep_ServerAttributeCount` both call `UpdateNoAuthReadiness()`.
2. That function compares **both** array sizes with their counts and stores the two "loaded" flags.
3. It executes `OnAbilityComponentReady` only when the component changes from not ready to ready.

Clients never call `Initialize` on the replicated objects.

The readiness test compares array sizes only. It does not check that every entry has resolved to an object, and it runs only when a count changes. If the server resets the component with `Activate(true)` and ends with the same counts in the same network update, clients see no count change and get no new callback.

### 3. Runtime additions

`AddAbility` and `AddAttribute` create and initialize the object immediately, register it as a replicated subobject, and mark the array item dirty. If the component has already instantiated its objects, they also update the replicated count and mark it dirty. They do not execute `OnAbilityComponentReady` on the server, and clients that are already ready normally get no new callback.

The class stays in the configuration list, so a later `Activate(true)` creates the added object again.

Call these functions only after the component has activated:

* **Before auto-activation:** `Activate(true)` destroys the object you just received and creates a new one from the class list. Do not keep that early pointer.
* **When nothing is instantiated, followed by `Activate(false)`:** this is the case on a component with `bAutoActivate` turned off, or after `DestroyAllAbilities` / `DestroyAllAttributes`. The array already holds your object, so instantiation hits `check(Abilities->IsEmpty())` (or the attribute equivalent) and the game asserts.

<!-- BUG: AddAbility or AddAttribute on a component with nothing instantiated makes the next Activate(false) fail check(IsEmpty) -->

### 4. Deactivation and teardown

| Call | Abilities | Attributes |
| :--- | :--- | :--- |
| `DeactivateAllAbilities` / `DeactivateAllAttributes` | `ForceDeactivateAbility()`, then `Deinitialize()` | `Deinitialize()`, which stops recharge and freezes the value until the next initialization |
| `DestroyAllAbilities` / `DestroyAllAttributes` | The same, then unregisters the subobject, empties the array, clears the "instantiated" flag, and updates the replicated count | The same |
| `Deactivate()` | Deactivate all | Deactivate all |
| `EndPlay()` (server) | Deactivate all, then destroy all | Deactivate all, then destroy all |

Despite their names, the `DeactivateAll...` functions make the objects unusable until they are initialized again. A deinitialized ability ignores `ActivateAbility`, and a deinitialized attribute ignores value changes. `Activate(false)` restores both and resets attributes to their initial values.

Because `EndPlay` deactivates and then destroys, `Deinitialize` runs twice on each object.

Destroying does not clear the "loaded" flags on the server, so `IsReadyForGameplay()` still returns `true` afterwards. The destroyed objects are left to garbage collection.

## Decoupling & Extension Points

* **Data-driven composition:** the two soft class lists decide what an actor can do. Subclass abilities and attributes in C++ or Blueprint and add them to the lists.
* **Readiness delegate:** `OnAbilityComponentReady` is the hook for binding to instances. It holds one binding only, so forward it from the owner if several systems need it.
* **Lookup by class:** consumers ask for a base class and receive the first child instance, so you can swap an implementation without changing the callers.
* **Virtual overrides:** `Activate`, `Deactivate`, and `EndPlay` are virtual. The instantiate and initialize helpers are private.

## Limitations & Edge Cases

* `Deactivate`, `DeactivateAll...`, and `DestroyAll...` use `check(GetOwner()->HasAuthority())`. Calling them on a client asserts.
* Classes are loaded with `LoadSynchronous()` during activation, which can cause a hitch. A class that fails to load is not handled.
* `InitializeAbilityDependency` and `InitializeAttributeDependency` assert if the owner is not a pawn, because the cast passes `nullptr` to `Initialize`. If you call them during component initialization, the component initializes that object a second time.
* Two entries of the same class are allowed. `GetAbility` without a `DevelopmentName` returns only the first.
* Nothing is synchronized. Use the component from the game thread.

## Related

* [Quick Start: Ability Component](limen-ability-system-quickstart-ability-component.md)
* [Module Overview](limen-ability-system-overview.md)
