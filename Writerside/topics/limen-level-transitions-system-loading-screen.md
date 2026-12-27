# Loading Screens

 | |
 :--- | :--- |
 **Module** | `LimenLevelTransitions` |
 **Entry Point** | `ULimenLevelTransitionSubsystem` |
 **Dependencies** | `Engine`, `DeveloperSettings`, `LimenWidgets`, `UMG`, `Slate`, `SlateCore`, `InputCore`, `MoviePlayer`, `RenderCore` |

## Overview & Problem Solved

A map load blocks the game thread, and the new map may still be unready when it returns: PSOs are compiling, levels are streaming, or gameplay objects are still preparing. This system puts a widget on screen for that whole period.

It hooks the engine map load delegates, so you keep using normal travel such as `UGameplayStatics::OpenLevel`. There is no "show loading screen" call. You configure:

* a **backend** (liaison) class that decides *how* the screen is presented,
* a **parameters** data asset per map, plus a default, that decides *what* is shown and for how long.

Use it for non-seamless map travel. It is not a general purpose "busy" overlay: nothing in the public API starts a transition by hand.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ULimenLevelTransitionSubsystem`](limen-level-transitions-api-ulimen-level-transition-subsystem.md) | Creates and owns the backend, forwards its two delegates and exposes state queries. |
 [`ULimenLoadingScreenLiaison`](limen-level-transitions-api-ulimen-loading-screen-liaison.md) | Abstract backend contract: `Initialize`, `Deinitialize`, state queries and delegate accessors. |
 [`ULimenMoviePlayerLoadingScreenLiaison`](limen-level-transitions-api-ulimen-movie-player-loading-screen-liaison.md) | **Default** backend. Hands the widget to the engine MoviePlayer and drives completion from Slate's pre-tick. |
 [`ULimenLyraLikeLoadingScreenLiaison`](limen-level-transitions-api-ulimen-lyra-like-loading-screen-liaison.md) | Alternative backend. A tickable object that adds the widget to the game viewport itself. |
 [`ULimenLoadingScreenParameters`](limen-level-transitions-api-ulimen-loading-screen-parameters.md) | Data asset: widget class, behaviour, display times, dismiss keys. |
 [`ELimenLoadingScreenBehaviour`](limen-level-transitions-api-elimen-loading-screen-behaviour.md) | `Timed`, `Dismissable` or `Persistent`. |
 [`ULimenLoadingScreenWidget`](limen-level-transitions-api-ulimen-loading-screen-widget.md) | Base widget (`ULimenWidget`) that listens for progress and completion. |
 [`ULimenLoadingScreenSettings`](limen-level-transitions-api-ulimen-loading-screen-settings.md) | Developer settings: backend class, per-map table, default parameters. |
 [`ILimenAsyncInitializer`](limen-level-transitions-api-ilimen-async-initializer.md) | Actors and components use it to hold the screen. See [Async Initialization](limen-level-transitions-system-async-initialization.md). |

The subsystem knows only the abstract liaison. The widget and game code need only the subsystem.

### Ownership

* The game instance owns the subsystem.
* The subsystem is the outer of the liaison and holds it in a `TStrongObjectPtr`. The liaison resolves its world through that outer.
* The subsystem owns the copied per-map table and default entry. The backend keeps **raw pointers** to both.
* The MoviePlayer backend holds the widget strongly. The Lyra-like backend holds it weakly and relies on the viewport to keep it alive.

### Subsystem Surface

 Member | Exposure | Result without a backend |
 :--- | :--- | :--- |
 `IsLoadingScreenActive()` | `BlueprintCallable` | `false` |
 `GetPSOsLeft()` | `BlueprintCallable` | `0` |
 `GetTotalPSOs()` | `BlueprintCallable` | `0` |
 `GetCurrentLoadingScreenParameters()` | `BlueprintCallable` | `nullptr` |
 `OnPSOProgressUpdated(int32 Total, int32 Remaining)` | C++ only (native multicast) | Never fires |
 `OnLoadingCompleted()` | C++ only (native multicast) | Never fires |

### Parameters Asset

 Property | Default | Meaning | MoviePlayer | Lyra-like |
 :--- | :--- | :--- | :--- | :--- |
 `LoadingScreenWidget` | None | Soft class of a `ULimenLoadingScreenWidget`, loaded synchronously. | Used | Used |
 `Behaviour` | `Timed` | `Timed`, `Dismissable` or `Persistent`. | Used | Used |
 `MinimumDisplayTime` | `3.0` s | Minimum time on screen. Not used by `Persistent`. | Used | Used |
 `PostCompleteDisplayTime` | `0` s | Extra hold time (editor clamps it to `0` or more). Not used by `Persistent`. | **Ignored** | Used |
 `KeysToDismiss` | `{ SpaceBar }` | Keys and mouse buttons that dismiss the screen; empty means any. Not used by `Timed`. | Used | Used |

<!-- BUG: ULimenMoviePlayerLoadingScreenLiaison (the default backend) never reads PostCompleteDisplayTime -->

### Behaviour Values

 Value | Closes by time | Closes by dismiss input |
 :--- | :--- | :--- |
 `Timed` | Yes | No |
 `Dismissable` | Yes | Yes, once loading work is complete |
 `Persistent` | No | Yes, once loading work is complete |

No behaviour closes the screen while loading work is pending. A dismiss input can close it before `MinimumDisplayTime`.

### Widget

[`ULimenLoadingScreenWidget`](limen-level-transitions-api-ulimen-loading-screen-widget.md) sets widget level `40`.

* `ShowWidgetMethod` adds its Slate content straight to the `UGameViewportClient` instead of calling `AddToViewport`, so the Lyra-like backend's widget can outlive the old world. `HideWidgetMethod` removes it.
* `NativeConstruct` subscribes to the two subsystem delegates and `NativeDestruct` unsubscribes.
* Each progress update calls the C++ virtual `PSOBatchingUpdated`, then the Blueprint event **On PSO Batching Updated**.
* Completion calls the C++ virtual `LoadingCompleted`, then the Blueprint event **On Loading Completed**.

The C++ virtuals are empty by default, so subclasses do not have to implement anything.

## Lifecycle & Data Flow

### 1. Initialization

`ShouldCreateSubsystem` returns `true` only if all of these hold:

1. The parent implementation allows it.
2. `LoadingScreenLiaison` is set and the class loads.
3. In editor binaries, `bDisplayLoadingScreenInEditor` is enabled.
4. The process is not a dedicated server or a commandlet.

`Initialize` then:

1. Copies `LoadingScreens` and `DefaultLoadingScreen` from the settings. Later settings changes are not picked up by this game instance.
2. Loads the backend class. If it is abstract, it stops here and the subsystem exists **without** a backend.
3. Creates the transient liaison.
4. Binds the two delegate forwarders.
5. Calls `Backend->Initialize(&LoadingScreens, &DefaultLoadingScreen)`.

The Lyra-like backend binds `PreLoadMapWithContext` and `PostLoadMapWithWorld` and enables conditional ticking. The MoviePlayer backend binds nothing unless `IsMoviePlayerEnabled()` is true; otherwise it binds playback started, playback finished, `PreLoadMapWithContext` and Slate's `OnPreTick`.

### 2. Runtime Execution

#### Selecting Parameters

Both backends react to `FCoreUObjectDelegates::PreLoadMapWithContext`:

1. Drop the previous widget and parameters and reset the transition state.
2. Walk the per-map table. An entry matches when the loading map name, with any PIE prefix removed, equals the key's long package name. The comparison ignores case, so `/Game/Maps/Level` does not match `/Game/Maps/Level_02`.
3. If nothing matched, or the matched asset failed to load, use `DefaultLoadingScreen`.
4. If that is also unavailable, show nothing and fire no completion for this load.

#### MoviePlayer Backend (default)

On map preload it:

1. Creates the widget with the loading game instance as owner.
2. In non-editor builds, pauses PSO batching, records the remaining count as the total and sets batch mode `Fast`.
3. Calls `SetupLoadingScreen` with these attributes:

 Attribute | Value |
 :--- | :--- |
 `WidgetLoadingScreen` | `TakeWidget()` of the created widget, or empty |
 `MinimumLoadingScreenDisplayTime` | `0` (the backend enforces the time itself) |
 `bAutoCompleteWhenLoadingCompletes` | `false` |
 `bWaitForManualStop` | `true` |
 `bAllowEngineTick` | `false` |
 `bMoviesAreSkippable` | `false` |
 `PlaybackType` | `MT_Normal` |

When playback starts, the transition becomes active and the start time is recorded. For `Dismissable` and `Persistent` screens an input preprocessor is registered.

Slate's `OnPreTick` then drives the backend on the game thread. It does nothing while `IsMovieCurrentlyPlaying()` is still `true`, which covers the `LoadMap` call itself. After that:

1. **Work phase.** In non-editor builds it resumes PSO batching, manually ticks render-thread tickables (the engine is not ticking), and broadcasts `OnPSOProgressUpdated` whenever the remaining count changes. It waits for the count to reach `0`, then for every async initializer to report done.
2. **Completion.** It broadcasts `OnLoadingCompleted` once. The screen is still visible at this point. If a listener restarts or tears down the transition, processing stops here.
3. **Hold phase.** `Persistent` screens wait for input. Other screens start hiding once the wall-clock time since playback started reaches `MinimumDisplayTime` minus the widget's hide animation duration (never below `0`).
4. **Hide.** It calls `HideWidget` with a callback that runs `StopMovie()` and `ForceCompletion()`. A transition id makes a late callback from an older transition harmless. Without a widget it stops the movie directly.

<!-- TODO: verify ULimenWidget::HideWidget invokes its callback here. This backend never calls ShowWidget, so the widget's IsHiding() returns true while it is on screen. The rendered travel automation test exercises this path. -->

A dismiss input is honored only after the work phase has finished. The preprocessor consumes every matching non-repeat press for the whole transition, including presses it ignores. With an empty `KeysToDismiss`, that is every key and mouse button press. Other input is not consumed.

When playback finishes, the preprocessor is removed, PSO batching is paused (non-editor), and the widget and parameters are released. The last PSO counts are kept.

#### Lyra-like Backend

On map preload it first restores world rendering and input, then selects parameters, sets a "preloading" flag and, if `GEngine` is initialized, shows the screen immediately. Showing it:

1. Creates the widget with the game instance as owner and calls `ShowWidget()`.
2. **Blocks input.** A preprocessor at index `0` swallows key presses, analog input, mouse movement, clicks, double clicks, wheel, gestures and motion. Key and mouse button releases pass through, so held inputs can be let go. For `Dismissable` and `Persistent` screens it also watches for dismiss presses.
3. Sets `bDisableWorldRendering` on the game viewport and `bHighPriorityLoadingLocal` on the world settings.
4. Ticks Slate once so the widget is drawn before the load blocks.
5. In non-editor builds, pauses PSO batching, sets batch mode `Background` and records the PSO counts.

`PostLoadMapWithWorld` clears the preloading flag, applies the performance settings again to the new world if the screen is up, and forces a garbage collection.

The backend ticks **only while its widget is visible**, including while the game is paused. Each tick:

1. Adds to the shown time. In non-editor builds it refreshes PSO counts, broadcasts changes and resumes batching if it is paused with work left.
2. Checks for **pending work**: the map is preloading, PSO precompiles remain (non-editor), an async initializer is working, or a streaming level has a pending state.
3. The first time there is no pending work, broadcasts `OnLoadingCompleted`. The screen is still visible.
4. Decides whether to keep the screen up:
   * pending work: yes, and any earlier dismiss request is discarded,
   * dismiss requested on a dismissable or persistent screen: no,
   * `Persistent`: yes,
   * shown time below `MinimumDisplayTime`: yes,
   * post-completion time below `PostCompleteDisplayTime`: yes,
   * otherwise: no.
5. When closing, restores world rendering and input, flushes pressed keys on local player controllers, calls `HideWidget(false)` and drops its widget reference.

The post-completion time is counted in world delta seconds, and only on ticks where there is no pending work **and** `MinimumDisplayTime` has already passed. A screen therefore closes after `PostCompleteDisplayTime` beyond whichever of the two finishes last.

If new work starts during the hold, the screen stays up again, but `OnLoadingCompleted` does not fire a second time for that map load.

Because the widget reference is dropped right away, `IsLoadingScreenActive()` returns `false` even if a hide animation is still playing.

### Backend Comparison

 Aspect | MoviePlayer (default) | Lyra-like |
 :--- | :--- | :--- |
 Engine ticks while waiting | No | Yes |
 `PostCompleteDisplayTime` | Ignored | Honored |
 `MinimumDisplayTime` measured by | Wall clock since playback start, less the hide animation | Accumulated tick time while visible |
 Waits for pending streaming levels | No explicit check | Yes |
 Input while the screen is up | Consumes only dismiss presses, and only when dismissable | Swallows everything except releases |
 World rendering flag | Not changed | Disabled |
 PSO batch mode | `Fast` | `Background` |
 `OnLoadingCompleted` fires | Before the screen hides | Before the screen hides |
 `GetCurrentLoadingScreenParameters()` after the transition | `nullptr` | Keeps the last asset until the next load |
 `IsLoadingScreenActive()` means | Movie playback is running | The widget is valid and visible |

### 3. Teardown

`Deinitialize` on the subsystem removes its bindings, calls `Backend->Deinitialize()` and releases the backend. It is safe to call twice.

* The **Lyra-like** backend disables ticking, restores world rendering and input, hides the widget instantly, resets its state and unbinds the map delegates.
* The **MoviePlayer** backend unbinds its delegates, removes the skip preprocessor, releases its references and invalidates the current transition, so a late finish or hide callback cannot report completion. It does not call `StopMovie()`.

## Decoupling & Extension Points

* **Custom backend.** Derive from `ULimenLoadingScreenLiaison`, the only exported liaison, and select it in project settings. Override every virtual: they use `PURE_VIRTUAL`, so the compiler does not enforce this. You must store the two delegates yourself and broadcast them.
* **Custom presentation.** Make a Widget Blueprint from `ULimenLoadingScreenWidget`, or from your own C++ subclass of it.
* **Per-map look and timing.** Add entries to `LoadingScreens`.
* **Readiness gating.** Implement [`ILimenAsyncInitializer`](limen-level-transitions-system-async-initialization.md).

The two built-in backends and `FLimenSkipInputProcessor` are declared in a public header without `LIMENLEVELTRANSITIONS_API`, so other modules cannot subclass the backends or call their non-inline members. Select the backends through settings. A custom backend also has to implement its own initializer scan and input handling, because those helpers are private to the module.

## Limitations & Edge Cases

* **No timeout.** A PSO count that never reaches `0` or an initializer that never finishes keeps the screen up. Dismiss input is ignored while work is pending.
* **Global delegates.** Neither backend checks that a map load or movie playback belongs to its own game instance. The MoviePlayer backend also reacts to playback it did not set up, and stops it once the work phase completes.
* **Editor binaries.** PSO tracking is compiled out, so progress is never reported.
* **First map, Lyra-like backend.** A load that starts before `GEngine` is initialized selects parameters but shows nothing and reports no completion.
* **No widget class, Lyra-like backend.** Nothing is shown, the backend never ticks and no completion fires.
* **No widget class, MoviePlayer backend.** The attributes then contain no content, so playback is not expected to start; no completion would fire, and PSO batching paused during preload would not be resumed by this backend. <!-- TODO: verify MoviePlayer behavior with empty loading screen attributes -->
* **PSO batching afterwards.** The MoviePlayer backend pauses batching when playback finishes. The Lyra-like backend leaves it paused if there was nothing to compile when the screen was shown.
* **World rendering, Lyra-like backend.** It sets `bDisableWorldRendering` to `false` at every map preload and at teardown, overriding any value your game set.
* **Garbage collection, Lyra-like backend.** A full collection is forced after every map load, whether or not a screen was shown.
* **Widget logic under MoviePlayer.** The engine does not tick while waiting, so do not rely on world timers or latent actions in the loading screen widget.
* **Seamless travel** does not go through `LoadMap`, so no screen is expected. <!-- TODO: verify against the engine version in use -->

## Related

* [Quick Start: Loading Screens](limen-level-transitions-quickstart-loading-screen.md)
* [Async Initialization](limen-level-transitions-system-async-initialization.md)
* [Module Overview](limen-level-transitions-overview.md)
