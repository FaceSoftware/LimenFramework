# Archive Pickup

| |
:--- | :--- |
**Module** | `LimenArchives` |
**Entry Point** | `ALimenArchiveItem` |
**Dependencies** | `LimenInteraction`, `LimenStorage`, `LimenCore`, `Core`, `CoreUObject`, `Engine` |

## Overview & Problem Solved

`ALimenArchiveItem` is the world object for a collectible entry, such as a note lying on a desk. Interacting with it registers its archive in the [Archive Collection](limen-archives-system-archive-collection.md), optionally plays an animation, and removes the actor from gameplay. In later sessions the actor removes itself on `BeginPlay`, because the archive is already collected.

The actor stores no save data of its own. Whether it should be present is derived from the collection.

Use `ULimenArchiveSubsystem::AddArchive` directly when an entry is granted without a world object, for example by a dialogue or objective.

## Architecture & Key Components

Type | Role |
:--- | :--- |
[`ALimenArchiveItem`](limen-archives-api-alimen-archive-item.md) | `ALimenInteractable` subclass that registers one archive class. |
[`ULimenArchiveSubsystem`](limen-archives-api-ulimen-archive-subsystem.md) | Receives the new archive and notifies other pickups. |
[`ULimenArchive`](limen-archives-api-ulimen-archive.md) | The class that the pickup instantiates. |
`ULimenInteractableComponent` | From `LimenInteraction`. All such components on the actor are deactivated when this actor is interacted with successfully. |

Member | Access | Meaning |
:--- | :--- | :--- |
`BoundArchiveClass` | Protected, `EditAnywhere` | Soft class of the archive to register. Editable on the class and on placed instances. |
`InteractAnimationTime` | Protected, `EditDefaultsOnly` | Seconds between collection and removal. Default `0`. |
`InteractAnimation(AnimationTime)` | Protected, `BlueprintImplementableEvent`, `BlueprintCosmetic` | Blueprint hook for the pickup animation. |
`HasAlreadyBeenArchived()` | Public, `BlueprintCallable`, `const` | Whether the collection holds an entry of exactly the bound class. Blueprint shows the result as execution pins (`ExpandBoolAsExecs`). |
`Interact(Controller, Pawn)` | Protected, `virtual` | Collects the archive. |

## Lifecycle & Data Flow

### 1. Initialization (`BeginPlay`)

1. Calls `Super::BeginPlay()`.
2. Gets `ULimenArchiveSubsystem`. Without a game instance or subsystem it stops here.
3. Binds `NewArchiveAdded` to `OnArchiveAdded`.
4. If `HasAlreadyBeenArchived()` is `true`, calls `RemoveFromGameplay()`.

`HasAlreadyBeenArchived()` returns `false` if no class is bound, there is no subsystem, or the class fails to load. Otherwise it loads the class synchronously and searches `GetItems<ULimenArchive>()` for an entry whose `GetClass()` equals it. A collected subclass of the bound class does not count.

### 2. Interaction

`Interact` first validates. It returns with no effect if no class is bound, the subsystem is missing, the class fails to load, or the class is abstract. In those cases `Super::Interact` is not called.

Otherwise it:

1. Calls `Super::Interact(InController, InPawn)`.
2. Creates the archive with the subsystem as its outer, or reuses the one this actor created before.
3. Unbinds its own `OnArchiveAdded` handler, so that registration does not remove it before the animation.
4. Calls `AddArchive`, which saves and broadcasts.
5. Calls `InteractionStopped(InController, InPawn)`.
6. Deactivates every `ULimenInteractableComponent` on the actor.
7. If `InteractAnimationTime` is nearly zero, calls `RemoveFromGameplay()`. Otherwise calls `InteractAnimation` and starts a timer that calls `RemoveFromGameplay()`.

`Interact` does not check `HasAlreadyBeenArchived()`. If it runs while another instance of the same class is already stored, a second entry is added. If the same actor is interacted with again, it reuses its archive object while that object is still valid, so `AddArchive` rejects it; the remaining steps run again.

The handler unbound in step 3 is not bound again.

<!-- TODO: verify in LimenInteraction what Super::Interact and InteractionStopped do, and which events call Interact -->

### 3. Collection elsewhere

When any archive is added, each pickup still listening loads its bound class and compares it with the new entry's class. On an exact match, the same rule as `HasAlreadyBeenArchived()`, it calls `RemoveFromGameplay()` immediately, without the animation. This removes other copies of the same pickup, and pickups for an entry granted by code. This path, like the `BeginPlay` check, does not deactivate the interactable components.

### 4. Teardown

The class does not override `EndPlay`. The delegate binding is dynamic and refers to the actor weakly, and the subsystem holds the collected archive.

## Decoupling & Extension Points

* **Data binding:** the pickup refers to the archive by soft class, so one actor class serves every entry.
* **Animation:** implement **Interact Animation** in a Blueprint subclass and set the duration.
* **Extra behavior:** override `Interact` in C++ and call `Super::Interact`. The base can return early without collecting, and it returns `void`.
* **Reacting elsewhere:** bind `ULimenArchiveSubsystem::OnArchiveAdded`. The pickup declares no delegates.

## Limitations & Edge Cases

* **Removal hides the actor, it does not destroy it.** [`RemoveFromGameplay()`](limen-core-api-limen-gameplay-actor.md) hides it and disables collision, and acts only with authority or on an autonomous proxy.
* **Exact class matching.** Both the `BeginPlay` check and the live notification require the bound class itself. Collecting a subclass leaves a pickup bound to its parent class in place.
* **Short or negative animation time.** Any `InteractAnimationTime` up to `UE_KINDA_SMALL_NUMBER`, including negative values, removes the pickup immediately and does not call `InteractAnimation`.
* **Components stay deactivated.** This class never reactivates the components that `Interact` deactivates.
* **Animation on dedicated servers.** `InteractAnimation` is cosmetic and does not run there.
* **Multiplayer.** The collection is not replicated. The entry is added only to the game instance on the machine that runs `Interact`.
* **Synchronous loading.** The bound class is loaded on `BeginPlay`, on interaction, and when an archive notification arrives.

<!-- TODO: verify that ALimenInteractable derives from ALimenGameplayActor, and the RemoveFromGameplay behavior described above -->
<!-- TODO: verify on which network role LimenInteraction calls Interact -->

## Related

* [Quick Start: Archive Pickup](limen-archives-quickstart-archive-pickup.md)
* [Archive Collection](limen-archives-system-archive-collection.md)
* [Module Overview](limen-archives-overview.md)
