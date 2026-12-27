# LimenLevelTransitions

 | |
 :--- | :--- |
 **Plugin** | `LimenCore` |
 **Module Type** | `Runtime` |
 **Loading Phase** | `Default` |
 **Primary Entry Point** | `ULimenLevelTransitionSubsystem` (`UGameInstanceSubsystem`) |
 **Configuration** | **Project Settings > Game > Limen - Loading Screens** (`Limen` config file) |

`LimenLevelTransitions` covers the gap between two maps. It shows a loading screen when a map load starts, keeps it up while shader pipeline (PSO) precompilation and your own startup work are still running, and tells listeners when that work is done.

The module has no startup or shutdown logic of its own. All behavior begins when the game instance creates `ULimenLevelTransitionSubsystem`, which creates one backend object (the *liaison*) chosen in project settings.

## Systems

 System | What it does | Topics |
 :--- | :--- | :--- |
 Loading Screens | Selects per-map settings, presents the widget through a swappable backend, handles dismiss input, tracks PSO progress and reports completion. | [System](limen-level-transitions-system-loading-screen.md), [Quick Start](limen-level-transitions-quickstart-loading-screen.md) |
 Async Initialization | Lets actors and actor components hold the loading screen until their startup work finishes. | [System](limen-level-transitions-system-async-initialization.md), [Quick Start](limen-level-transitions-quickstart-async-initialization.md) |

## Public Types

 Type | Kind | Header | System |
 :--- | :--- | :--- | :--- |
 [`ULimenLevelTransitionSubsystem`](limen-level-transitions-api-ulimen-level-transition-subsystem.md) | Class | `Subsystems/LimenLevelTransitionSubsystem.h` | Loading Screens |
 [`ULimenLoadingScreenLiaison`](limen-level-transitions-api-ulimen-loading-screen-liaison.md) | Abstract class | `Objects/LimenLoadingScreenLiaison.h` | Loading Screens |
 [`ULimenLyraLikeLoadingScreenLiaison`](limen-level-transitions-api-ulimen-lyra-like-loading-screen-liaison.md) | Class (not exported) | `Objects/LimenLoadingScreenLiaison.h` | Loading Screens |
 [`ULimenMoviePlayerLoadingScreenLiaison`](limen-level-transitions-api-ulimen-movie-player-loading-screen-liaison.md) | Class (not exported) | `Objects/LimenLoadingScreenLiaison.h` | Loading Screens |
 [`ULimenLoadingScreenParameters`](limen-level-transitions-api-ulimen-loading-screen-parameters.md) | Data asset | `Objects/LimenLoadingScreenParameters.h` | Loading Screens |
 [`ELimenLoadingScreenBehaviour`](limen-level-transitions-api-elimen-loading-screen-behaviour.md) | Enum | `Objects/LimenLoadingScreenParameters.h` | Loading Screens |
 [`ULimenLoadingScreenWidget`](limen-level-transitions-api-ulimen-loading-screen-widget.md) | UMG widget class | `UMG/LimenLoadingScreenWidget.h` | Loading Screens |
 [`ULimenLoadingScreenSettings`](limen-level-transitions-api-ulimen-loading-screen-settings.md) | Developer settings | `Developer/LimenLoadingScreenSettings.h` | Loading Screens |
 [`ULimenAsyncInitializer`](limen-level-transitions-api-ulimen-async-initializer.md) / [`ILimenAsyncInitializer`](limen-level-transitions-api-ilimen-async-initializer.md) | Interface | `Interface/LimenAsyncInitializer.h` | Async Initialization |
 [`FLimenSkipInputProcessor`](limen-level-transitions-api-flimen-skip-input-processor.md) | Input processor (not exported) | `Objects/LimenLoadingScreenLiaison.h` | Loading Screens |
 [`FLimenLevelTransitionsModule`](limen-level-transitions-api-flimen-level-transitions-module.md) | Module class (not exported) | `LimenLevelTransitions.h` | Module startup; both methods are empty |

## Dependencies

From `LimenLevelTransitions.Build.cs`:

 Visibility | Modules |
 :--- | :--- |
 Public | `Core`, `Engine`, `DeveloperSettings`, `LimenCore`, `LimenWidgets`, `LimenGlobalRandomStream` |
 Private | `CoreUObject`, `Engine`, `Slate`, `SlateCore`, `UMG`, `RenderCore`, `EnhancedInput`, `MoviePlayer`, `InputCore`, `LimenCore`, `LimenWidgets` |

* `LimenWidgets` supplies `ULimenWidget`, the base class of the loading screen widget.
* `LimenGlobalRandomStream` is included by the settings header, but the module's code uses nothing from it.
* Public headers use Slate, input and UMG types that come from private dependencies. The subsystem header includes the liaison header, which includes a Slate header. If your module includes these headers, list `UMG`, `Slate`, `SlateCore` and `InputCore` as needed in your own `.Build.cs`.

The `LimenCore` plugin enables `EnhancedInput`, `GameplayCameras`, `EngineCameras`, `AutomationUtils`, `OnlineSubsystem` and `OnlineSubsystemUtils`.

## Where It Runs

 Environment | Behavior |
 :--- | :--- |
 Dedicated server, commandlet | The subsystem is not created. |
 Editor binaries with `bDisplayLoadingScreenInEditor` off | The subsystem is not created. |
 Editor binaries | PSO tracking is compiled out (`#if !WITH_EDITOR`), so PSO counts stay at `0`. |
 Play In Editor with the default MoviePlayer backend | The engine MoviePlayer is not enabled in the editor, so no screen is shown. <!-- TODO: verify IsMoviePlayerEnabled() behavior for PIE against the engine version in use --> |

## Automation Tests

The module ships tests under `Private/Tests` (compiled with `WITH_DEV_AUTOMATION_TESTS`):

 Test path prefix | Covers |
 :--- | :--- |
 `Limen.Core.LevelTransitions` | Initializer gating, single completion per transition, teardown, per-map selection, missing backend, MoviePlayer lifecycle. |
 `LimenIntegration.Travel.Core.LevelTransitions` | Real single and repeated map travel. Needs a standalone `-game` world. |
 `LimenIntegration.Rendered.Core.LevelTransitions` | Loading screen presentation during real travel. Also needs a real RHI and an enabled MoviePlayer. |
