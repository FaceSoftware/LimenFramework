# Level Travel

| |
:--- | :--- |
**Module** | `LimenLevels` |
**Entry Point** | `ULimenLevelManagerSubsystem` (`UGameInstanceSubsystem`) |
**Dependencies** | Public: `Core`, `CoreUObject`, `DeveloperSettings`, `Engine`. Private: `Slate`, `SlateCore` |

## Overview & Problem Solved

Unreal has different calls for opening a map offline, hosting it, and moving a client. This system puts them behind one subsystem, uses a context enum to choose between offline and server travel, and adds shortcuts for the levels defined by [Level Configuration](limen-levels-system-level-configuration.md). Because it is a game instance subsystem, it stays alive across level changes.

Use it for simple level flow: startup, main menu, ordered game levels, game end, joining a server by address, and replaying the last travel. Use the engine APIs directly if you need to control travel flags, receive travel results, or show loading progress.

## Architecture & Key Components

Type | Role |
:--- | :--- |
[`ULimenLevelManagerSubsystem`](limen-levels-api-ulimen-level-manager-subsystem.md) | Resolves the requested level or address and starts the travel. |
[`ELevelOpenContext`](limen-levels-api-e-level-open-context.md) | `BlueprintType` enum: `Local`, `Connect` (unsupported for opening levels), `Server`. |
[`ULimenLevelsDeveloperSettings`](limen-levels-api-ulimen-levels-developer-settings.md) | Supplies the configured levels and the `bUseSubsystem` toggle. |
[`FLevelLoadedDelegate`](limen-levels-api-f-level-loaded-delegate.md) | Dynamic delegate type with one `UWorld* LoadedLevel` parameter. It is declared in the subsystem header, but the module never binds or executes it. |

Warnings from the subsystem use the `LogLimenLevels` log category. It is defined inside the subsystem's `.cpp` file, so other modules cannot log to it.

### Operations

Function | Blueprint | Behavior |
:--- | :--- | :--- |
`bool OpenInitializationLevel()` | Callable | Returns `false` if no level is configured or its package does not exist. Otherwise opens it offline and returns `true`. |
`void OpenMainMenu()` | Callable | Opens the main menu offline. Does nothing if it is not configured. |
`void OpenGameEndLevel()` | Callable | Opens the game end level offline. Does nothing if it is not configured. |
`void OpenGameLevel(Context, Index, Options)` | Callable | Does nothing if `Index` is out of range. Otherwise calls `OpenLevel`. Defaults: `Local`, `0`, empty. |
`void OpenLevel(Level, Context, Options)` | Callable | Converts `Level` to its long package name and travels according to `Context`. `Connect` only logs a warning. |
`void OpenLevelWithGameMode(Level, Context, GameMode, Options)` | Callable | If `GameMode` is set, appends `?game=<class path>` to `Options`, then calls `OpenLevel`. |
`void ConnectToServer(Address, Options)` | Callable | Client-travels the first player controller to `Address`. Logs a warning and does nothing if the address is empty or there is no player controller. |
`void RedoLastLevelTravel()` | Callable | Travels again to the world context's last URL. |
`bool IsGameLevelIndexValid(Index)` | C++ only | Forwards to the settings. |
`int32 GetGameLevelIndex(World)` | C++ only | Forwards to the settings. |
`static int32 GetIndexOfGameLevel(World)` | C++ only | Asserts that `World` is not null, then forwards to the settings. Works without a subsystem instance. |

## Lifecycle & Data Flow

### Initialization

1. `ShouldCreateSubsystem` calls the base implementation and then returns `ULimenLevelsDeveloperSettings::ShouldUseSubsystem()`. With the default `bUseSubsystem = false`, `GetSubsystem<ULimenLevelManagerSubsystem>()` returns `nullptr`.
2. `Initialize` calls `Super::Initialize`.
3. **Non-editor builds only** (`#if !WITH_EDITOR`): if `InitializationLevel` is set, the subsystem passes its long package name to `UGameMapsSettings::SetGameDefaultMap` and calls `SaveConfig()`.

Game instance subsystems initialize before the engine reads the default map in `StartGameInstance`, so this value can also affect the current launch. A map given on the command line still takes priority. In editor builds, including Play In Editor, the default map is not touched.

<!-- TODO: verify in a packaged build that the initialization level is loaded on the first launch, and where SaveConfig() persists GameDefaultMap -->

The saved value persists. Clearing `InitializationLevel` or disabling the subsystem later does not restore the previous default map on a machine where it was already written.

### Runtime Execution

#### Opening a level

`OpenGameLevel` checks the index, reads the soft reference from the settings, and calls `OpenLevel`. `OpenLevel` takes the reference's long package name (`Path`) without loading the map, removes one leading `?` from a copy of `Options`, and switches on `Context`:

Context | Engine call | Resulting URL | Who should call it |
:--- | :--- | :--- | :--- |
`Local` | `UGameplayStatics::OpenLevel(this, Path, true, Options)` | `Path`, or `Path?Options`. Absolute travel. | Standalone game, or a player leaving a session. |
`Server` | `World->ServerTravel(URL, false, false)` | `Path?listen`, or `Path?listen?Options`. Relative travel. | The server or host. |
`Connect` | None | None | Do not use. It logs `the Connect context cannot open level` and returns. |

Because of the normalization, `Difficulty=2` and `?Difficulty=2` produce the same URL in every supported context. Separate further options with `?`, for example `Difficulty=2?Mode=Hard`.

The return value of `ServerTravel` is ignored.

#### Opening with a game mode

`OpenLevelWithGameMode` appends `?game=<class path>` to `Options` when `GameMode` is not null, then calls `OpenLevel`. With empty `Options`, the leading `?` of the appended text is the one that `OpenLevel` removes, so no doubled separator results.

#### Configured shortcuts

`OpenMainMenu` and `OpenGameEndLevel` return silently if their level is not configured. Otherwise they travel offline by long package name, without options and without checking that the package exists.

`OpenInitializationLevel` also travels offline by long package name, but first validates the target:

1. If `InitializationLevel` is null, it returns `false` without logging.
2. If `FPackageName::DoesPackageExist` fails, it logs a warning and returns `false`.
3. Otherwise it requests the travel and returns `true`. `true` means the travel was requested, not that the map finished loading.

#### Joining a server

`ConnectToServer(Address, Options)` is independent of `ELevelOpenContext`:

1. If `Address` is empty, it logs a warning and returns.
2. If there is no world or no first player controller, it logs a warning and returns.
3. It removes one leading `?` from `Options` and calls `ClientTravel(URL, TRAVEL_Absolute, false)` on the first player controller. `URL` is `Address`, or `Address?Options`.

The address is not validated. The C++ declaration has no default for `Options`, so pass an empty `FString` when you have none.

#### Travel timing

Travel is queued by the engine and happens on a later tick. The functions return before the new level is loaded, report no travel result, and fire no delegate.

### Replaying the Last Travel

`RedoLastLevelTravel` asserts that the game instance exists and reads `GetWorldContext()->LastURL`.

* If `IsRunningDedicatedServer()` is true, it calls `ServerTravel(URL, false, false)` inside `verify`, so a refused travel asserts in builds with checks.
* Otherwise it asserts that a first player controller exists and calls `ClientTravel(URL, TRAVEL_Absolute, false)` on it. A listen server host takes this path too, so connected clients are not carried along as they would be by a server travel.

### Teardown

`Deinitialize` only calls `Super::Deinitialize`. The subsystem holds no state, handles, or delegate bindings.

## Decoupling & Extension Points

* **Configuration is separate.** Which maps are used is data; see [Level Configuration](limen-levels-system-level-configuration.md).
* **No hooks.** The travel functions are not virtual, there are no `BlueprintNativeEvent` or interface extension points, and the travel helpers are private. The only virtual methods are the standard subsystem overrides (`ShouldCreateSubsystem`, `Initialize`, `Deinitialize`).
* **Subclassing does not replace it.** Unreal creates an instance of every non-abstract game instance subsystem class. A C++ subclass would exist next to `ULimenLevelManagerSubsystem`, not instead of it.
* **Load notification.** For a callback after loading, bind an engine delegate such as `FCoreUObjectDelegates::PostLoadMapWithWorld`.

## Limitations & Edge Cases

* **`Connect` context.** It remains selectable in C++ and Blueprint, but it never travels. Use `ConnectToServer`.
* **Uneven validation.** Only `OpenInitializationLevel` checks that the map package exists. `OpenMainMenu`, `OpenGameEndLevel`, `OpenGameLevel`, `OpenLevel`, and `OpenLevelWithGameMode` pass a stale reference straight to the engine.
* **Null levels.** `OpenLevel` and `OpenLevelWithGameMode` do not validate `Level`. `OpenGameLevel` validates the index but not whether that entry is assigned.
* **No success result.** All travel functions except `OpenInitializationLevel` return `void`.
* **`ConnectToServer` on a server.** It uses the world's first player controller and does not check that it is local. Call it on the client that should join; on a server, that controller can belong to a remote player.
* **No authority check.** The `Server` context does not verify that the caller is the server.
* **PIE dedicated server.** `IsRunningDedicatedServer()` is false for an in-editor dedicated server, so `RedoLastLevelTravel` takes the client path there.
* **PIE index lookup.** `GetGameLevelIndex` and `GetIndexOfGameLevel` do not strip the PIE prefix. See [Level Configuration](limen-levels-system-level-configuration.md#limitations-edge-cases).

## Related

* [Quick Start: Level Travel](limen-levels-quickstart-level-travel.md)
* [Level Configuration](limen-levels-system-level-configuration.md)
* [Module Overview](limen-levels-overview.md)
