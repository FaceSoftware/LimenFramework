# LimenGameFramework

 | |
 :--- | :--- |
 **Plugin** | `LimenCore` |
 **Type** | `Runtime` |
 **Loading Phase** | `Default` |
 **Module Class** | `FLimenGameFrameworkModule` (empty `StartupModule` / `ShutdownModule`) |

## Overview

`LimenGameFramework` provides base classes for the Unreal gameplay framework: game mode, game state, player state, player controller, character, HUD and AI controller. A project subclasses these classes instead of the engine ones and receives:

* discovery and spawning of gameplay manager actors;
* a replicated registry of connected players;
* input-mode switching and pause-request delegates on the player controller;
* a character preconfigured with the Limen movement and ability components;
* HUD-side widget creation and visibility helpers;
* an AI controller that owns its behavior tree, blackboard and perception components and caches stimuli.

`ALimenGameModeBase` wires the default classes in its constructor and enables seamless travel:

 Game Mode Property | Default Class |
 :--- | :--- |
 `DefaultPawnClass` | `ALimenCharacterBase` |
 `PlayerControllerClass` | `ALimenPlayerControllerBase` |
 `HUDClass` | `ALimenBaseHUD` |
 `PlayerStateClass` | `ALimenPlayerStateBase` |
 `GameStateClass` | `ALimenGameStateBase` |

`ALimenBaseHUD` is declared `Abstract`, so the engine cannot spawn the default `HUDClass`. Set `HUDClass` to a concrete HUD subclass in your game mode to get a HUD.

<!-- BUG: ALimenGameModeBase sets HUDClass to ALimenBaseHUD, which is declared Abstract and cannot be spawned -->

The AI controller is not wired by the game mode. Assign it through a pawn's `AIControllerClass`.

## Systems

 System | Entry Point | Architecture | Quick Start |
 :--- | :--- | :--- | :--- |
 Gameplay Managers | `ALimenGameModeBase` | [Architecture](limen-game-framework-system-gameplay-managers.md) | [Setup](limen-game-framework-quickstart-gameplay-managers.md) |
 Player Registry | `ALimenGameStateBase` | [Architecture](limen-game-framework-system-player-registry.md) | [Setup](limen-game-framework-quickstart-player-registry.md) |
 Player Control | `ALimenPlayerControllerBase` | [Architecture](limen-game-framework-system-player-control.md) | [Setup](limen-game-framework-quickstart-player-control.md) |
 Character Base | `ALimenCharacterBase` | [Architecture](limen-game-framework-system-character-base.md) | [Setup](limen-game-framework-quickstart-character-base.md) |
 HUD Widgets | `ALimenBaseHUD` | [Architecture](limen-game-framework-system-hud-widgets.md) | [Setup](limen-game-framework-quickstart-hud-widgets.md) |
 AI Controller | `ALimenAIControllerBase` | [Architecture](limen-game-framework-system-ai-controller.md) | [Setup](limen-game-framework-quickstart-ai-controller.md) |

## Public Types

 Type | Header | System |
 :--- | :--- | :--- |
 [`ALimenGameModeBase`](limen-game-framework-api-limen-game-mode-base.md), [`FGamePauseDelegate`](limen-game-framework-api-limen-game-mode-base.md) | `GameMode/LimenGameModeBase.h` | Gameplay Managers |
 [`ALimenLobbyGameMode`](limen-game-framework-api-limen-lobby-game-mode.md) | `GameMode/LimenLobbyGameMode.h` | Player Registry |
 [`ALimenGameStateBase`](limen-game-framework-api-limen-game-state-base.md), [`FReplicatedPlayerArray`](limen-game-framework-api-replicated-player-array.md), [`FReplicatedPlayerArrayItem`](limen-game-framework-api-replicated-player-array-item.md), [`FPlayerListChanged`](limen-game-framework-api-limen-game-state-base.md) | `GameState/LimenGameStateBase.h` | Player Registry |
 [`ALimenLobbyGameState`](limen-game-framework-api-limen-lobby-game-state.md) | `GameState/LimenLobbyGameState.h` | Player Registry |
 [`ALimenPlayerStateBase`](limen-game-framework-api-limen-player-state-base.md) | `PlayerState/LimenPlayerStateBase.h` | Player Registry |
 [`ALimenPlayerControllerBase`](limen-game-framework-api-limen-player-controller-base.md), [`EPauseReason`](limen-game-framework-api-limen-player-controller-base.md), [`ELimenInputMode`](limen-game-framework-api-limen-player-controller-base.md) | `PlayerController/LimenPlayerControllerBase.h` | Player Control |
 [`ALimenCharacterBase`](limen-game-framework-api-limen-character-base.md), [`FCharacterCrouchDelegate`](limen-game-framework-api-limen-character-base.md), [`FInputDelegate`](limen-game-framework-api-limen-character-base.md) | `Pawn/LimenCharacterBase.h` | Character Base |
 [`ALimenBaseHUD`](limen-game-framework-api-limen-base-hud.md), [`DECLARE_WIDGET_ACCESSORS`](limen-game-framework-api-limen-base-hud.md) | `HUD/LimenBaseHUD.h` | HUD Widgets |
 [`ALimenAIControllerBase`](limen-game-framework-api-limen-ai-controller-base.md) | `AIController/LimenAIControllerBase.h` | AI Controller |
 [`FLimenGameFrameworkModule`](limen-game-framework-api-limen-game-framework-module.md) | `LimenGameFramework.h` | Module lifecycle |

## Dependencies

 Scope | Modules (from `LimenGameFramework.Build.cs`) |
 :--- | :--- |
 Public | `Core`, `Engine`, `LimenCore`, `AIModule`, `GameplayTags`, `UMG`, `LimenWidgets` |
 Private | `CoreUObject`, `Engine`, `Slate`, `SlateCore`, `EnhancedInput`, `NetCore`, `OnlineSubsystem`, `OnlineSubsystemUtils`, `LimenNotifications`, `LimenLocomotion`, `LimenAbilitySystem`, `LimenLevelTransitions`, `LimenUpgrades` |

 `UMG` and `LimenWidgets` are public because `HUD/LimenBaseHUD.h` includes their headers. When your own code uses types from another module, list that module in your `.Build.cs`. Each Quick Start shows the list it needs.

 The module source makes no calls into `EnhancedInput`, `OnlineSubsystem`, `OnlineSubsystemUtils` or `LimenUpgrades`. A `LimenLevelTransitions` header is included by the player controller but nothing from it is used.

## Automation Tests

The module ships development automation tests under `Private/Tests/`:

 Test | Covers |
 :--- | :--- |
 `Limen.GameFramework.PlayerRegistry.BasicMembership` | Null and duplicate rejection, removal, change notification count. |
 `Limen.GameFramework.PlayerRegistry.Lifecycle` | Registry contents on the base `ALimenGameStateBase`. |
 `Limen.GameFramework.PawnBindingLifecycle` | `BindPawnDelegates` / `UnbindPawnDelegates` across pawn replacement and unpossession. |
