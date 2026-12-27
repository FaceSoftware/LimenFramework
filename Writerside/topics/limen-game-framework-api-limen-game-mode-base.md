# ALimenGameModeBase

 | |
 :--- | :--- |
 **Module** | `LimenGameFramework` |
 **Header** | `#include "GameMode/LimenGameModeBase.h"` |
 **Inherits** | `AGameModeBase` |
 **Reflection** | `UCLASS(Blueprintable)` |

## Purpose & Role

`ALimenGameModeBase` supplies the server-side orchestration layer for Limen gameplay. It selects the module's standard pawn, player controller, HUD, player state, and game state; loads or adopts gameplay-manager actors; keeps weak references to those managers; routes player membership changes to the game-state registry; and emits pause-state notifications. Subclass it for a game's authoritative rules, override the supplied hooks as needed, and configure `ManagersClassList` with manager classes to load during game initialization. Note that its default `HUDClass` is `ALimenBaseHUD`, which is abstract; a concrete HUD subclass is required for the engine to spawn a HUD.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `OnGamePauseStateChanged` | `FGamePauseDelegate` | No listeners | `BlueprintAssignable` | Dynamic multicast event carrying `true` after a successful pause and `false` after a successful clear-pause operation. |
| `ManagersClassList` | `TSet<TSoftClassPtr<ALimenGameplayManager>>` | Empty | `EditDefaultsOnly, Category="Classes"` | Soft manager classes synchronously loaded and spawned from `InitGame`. |
| `bFullyFlushLevelStreamingAtStart` | `bool` | `true` | `EditDefaultsOnly, Category="Level Streaming"` | When true, `InitGame` flushes world level streaming after existing and configured managers have been bound/spawned. |
| `ManagersList` | `TMap<TSubclassOf<ALimenGameplayManager>, TWeakObjectPtr<ALimenGameplayManager>>` | Empty | Private, C++ only | Live manager registry keyed by class; weak references do not own manager actors. |
| `LimenGameState` | `TWeakObjectPtr<ALimenGameStateBase>` | Unset | Private, C++ only | Cached game state refreshed by `GetLimenGameState`. |

`FGamePauseDelegate` is declared as a dynamic multicast delegate with one `bool` parameter; it has no separate type-specific API page.

## Functions

### `ALimenGameModeBase`

```cpp
explicit ALimenGameModeBase(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
```
* **Specifiers:** C++ constructor.
* **Parameters:** `ObjectInitializer` — Unreal object initializer passed to `AGameModeBase`.
* **Returns:** None.
* **Behavior:** Enables ticking while paused, enables seamless travel, sets the five default Limen gameplay classes, and initializes `bFullyFlushLevelStreamingAtStart` to `true`.

### `InitGame`

```cpp
virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
```
* **Specifiers:** C++ override.
* **Parameters:** `MapName`, `Options`, `ErrorMessage` — forwarded to the superclass.
* **Returns:** None.
* **Behavior:** Calls the superclass, registers manager actors already in the world, synchronously loads and spawns configured manager classes, then calls `GetWorld()->FlushLevelStreaming()` when `bFullyFlushLevelStreamingAtStart` is true. Invalid soft classes and failed spawns are reported with `ensureAlwaysMsgf` and skipped.

### `PostLogin`

```cpp
virtual void PostLogin(APlayerController* NewPlayer) override;
```
* **Specifiers:** C++ override.
* **Parameters:** `NewPlayer` — player controller that completed login.
* **Returns:** None.
* **Behavior:** Calls the superclass, obtains the Limen game state, then adds `NewPlayer->PlayerState` to its player registry.

### `Logout`

```cpp
virtual void Logout(AController* Exiting) override;
```
* **Specifiers:** C++ override.
* **Parameters:** `Exiting` — controller leaving the game.
* **Returns:** None.
* **Behavior:** If `Exiting` is a player controller, removes its player state from the Limen registry before calling the superclass.

### `SetPause`

```cpp
virtual bool SetPause(APlayerController* PC, FCanUnpause CanUnpauseDelegate = FCanUnpause()) override;
```
* **Specifiers:** C++ override.
* **Parameters:** `PC` — requesting player controller; `CanUnpauseDelegate` — optional engine unpause predicate.
* **Returns:** The superclass result.
* **Behavior:** Calls the superclass and broadcasts `OnGamePauseStateChanged(true)` only if pausing succeeds.

### `ClearPause`

```cpp
virtual bool ClearPause() override;
```
* **Specifiers:** C++ override.
* **Parameters:** None.
* **Returns:** The superclass result.
* **Behavior:** Calls the superclass and broadcasts `OnGamePauseStateChanged(false)` only if clearing the pause succeeds.

### `Tick`

```cpp
virtual void Tick(float DeltaSeconds) override;
```
* **Specifiers:** C++ override.
* **Parameters:** `DeltaSeconds` — frame delta forwarded to state ticking.
* **Returns:** None.
* **Behavior:** Calls the superclass and, when `GameState` is set, delegates to `TickGameState`.

### `GetLimenGameState`

```cpp
ALimenGameStateBase* GetLimenGameState();
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** The current `ALimenGameStateBase`.
* **Behavior:** Refreshes the weak cache with `GetGameState<ALimenGameStateBase>()`, asserts with `check` if the cast is invalid, then returns the cached pointer.

### `GetManager<T>`

```cpp
template<typename T>
T* GetManager() const;
```
* **Specifiers:** C++ template; compile-time requirement that `T` derives from `ALimenGameplayManager`.
* **Parameters:** None.
* **Returns:** The first registered manager that casts to `T`, or `nullptr`.
* **Behavior:** Iterates the weak manager registry and returns the first successful cast. If multiple managers match, iteration order determines which one is returned.

### `GetManager<T>` (by class)

```cpp
template<typename T>
T* GetManager(const TSubclassOf<ALimenGameplayManager>& ManagerClass) const;
```
* **Specifiers:** C++ template; compile-time requirement that `T` derives from `ALimenGameplayManager`.
* **Parameters:** `ManagerClass` — class filter tested with `IsA`.
* **Returns:** The first matching manager cast to `T`, or `nullptr` if none matches.
* **Behavior:** Iterates registered managers and returns the first entry whose instance `IsA(ManagerClass)` and casts to `T`.

### `GetManagers<T>`

```cpp
template<typename T>
TArray<T*> GetManagers() const;
```
* **Specifiers:** C++ template; compile-time requirement that `T` derives from `ALimenGameplayManager`.
* **Parameters:** None.
* **Returns:** Array of registered instances castable to `T`; when `T` is exactly `ALimenGameplayManager`, it appends each weak reference's resolved pointer directly.
* **Behavior:** Builds a new array from the weak registry; derived types are included only when their cast succeeds.

### `ResetManagers`

```cpp
void ResetManagers();
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Calls `Reset()` on each manager in the registry.

### `RegisterActorWithManager<T>`

```cpp
template<typename ManagerClass>
void RegisterActorWithManager(AActor* Actor, const FGameplayTag& Id);
```
* **Specifiers:** C++ template; `ManagerClass` must derive from `ALimenGameplayManager`.
* **Parameters:** `Actor` — actor to register; `Id` — registry gameplay tag.
* **Returns:** None.
* **Behavior:** Retrieves all managers castable to `ManagerClass` and calls `NotifyActorRegistry(Id, Actor)` on each.

### `RegisterActorWithManager`

```cpp
void RegisterActorWithManager(AActor* Actor, const FGameplayTag& Id);
```
* **Specifiers:** C++ only.
* **Parameters:** `Actor` — actor to register; `Id` — registry gameplay tag.
* **Returns:** None.
* **Behavior:** Calls `NotifyActorRegistry(Id, Actor)` on every registered manager.

### `BeginPlay`

```cpp
virtual void BeginPlay() override;
```
* **Specifiers:** C++ override, protected.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Calls only the superclass implementation.

### `InitSeamlessTravelPlayer`

```cpp
virtual void InitSeamlessTravelPlayer(AController* NewController) override;
```
* **Specifiers:** C++ override, protected.
* **Parameters:** `NewController` — controller entering after seamless travel.
* **Returns:** None.
* **Behavior:** Calls the superclass, obtains the checked Limen game state, then adds the player state's membership when `NewController` is a player controller.

### `InitialLevelStreamingComplete`

```cpp
virtual void InitialLevelStreamingComplete();
```
* **Specifiers:** C++ virtual, protected.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Empty extension hook called from `InitGame` after `GetWorld()->FlushLevelStreaming()` when `bFullyFlushLevelStreamingAtStart` is true. It runs before actors' `BeginPlay`, allowing subclasses to perform work after initial streaming completes.

### `TickGameState`

```cpp
virtual void TickGameState(AGameStateBase* InGameState, float DeltaSeconds);
```
* **Specifiers:** C++ virtual, protected.
* **Parameters:** `InGameState` — state whose `PlayerArray` is processed; `DeltaSeconds` — frame delta passed to each player-state hook.
* **Returns:** None.
* **Behavior:** Iterates `InGameState->PlayerArray` and invokes `TickPlayerState` for each entry.

### `TickPlayerState`

```cpp
virtual void TickPlayerState(APlayerState* InPlayerState, float DeltaSeconds);
```
* **Specifiers:** C++ virtual, protected.
* **Parameters:** `InPlayerState` — player state being updated; `DeltaSeconds` — frame delta.
* **Returns:** None.
* **Behavior:** Empty extension hook in the base implementation.

### `SetupManuallyPlacedManagers`

```cpp
virtual void SetupManuallyPlacedManagers();
```
* **Specifiers:** C++ virtual, private.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Iterates world actors of type `ALimenGameplayManager`, binds each to this game mode, and stores its class and weak object pointer in `ManagersList`.

### `SpawnManagers`

```cpp
virtual void SpawnManagers();
```
* **Specifiers:** C++ virtual, private.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Synchronously loads each non-null class in `ManagersClassList`, attempts to spawn it in the world, then binds and records each valid instance. Null classes, invalid loaded classes, and failed spawns are reported and skipped.

## Delegates & Events

| Name | Signature | When It Fires |
| :--- | :--- | :--- |
| `OnGamePauseStateChanged` (`FGamePauseDelegate`) | `void(bool bIsPaused)` | After `Super::SetPause` succeeds (`true`) or `Super::ClearPause` succeeds (`false`); failed operations do not broadcast. |

## Lifecycle & Usage Notes

The game mode is authoritative and created per world by Unreal. `InitGame` first adopts level-placed managers, then loads and spawns configured managers; manager class soft references are loaded synchronously at this point. It also optionally flushes streaming immediately afterward. `PostLogin`, `Logout`, and `InitSeamlessTravelPlayer` maintain membership in `ALimenGameStateBase`. The player-state update hook is invoked from game-mode tick, including while paused because the constructor enables paused ticking. `GetLimenGameState` is a checked accessor and asserts if the configured world does not use the Limen game state.

<!-- BUG: The constructor assigns abstract ALimenBaseHUD to HUDClass, so the default HUD cannot be spawned until a game mode selects a concrete HUD subclass. -->

## Related
* [Gameplay Managers System](limen-game-framework-system-gameplay-managers.md)
* [Quick Start: Gameplay Managers](limen-game-framework-quickstart-gameplay-managers.md)
* [Module Overview](limen-game-framework-overview.md)