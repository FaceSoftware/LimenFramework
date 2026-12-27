# Settings Subsystem

 | |
 :--- | :--- |
 **Module** | `LimenModularSettings` |
 **Entry Point** | `ULimenModularSettingsSubsystem` |
 **Dependencies** | `Core`, `DeveloperSettings`, `LimenStorage`, `LimenSaveSystem` (public); `CoreUObject`, `Engine` (private) |

## Overview & Problem Solved

Settings need one owner that hosts them for a player, saves them, restores them, and reapplies them when the player's controller or pawn changes. `ULimenModularSettingsSubsystem` is that owner.

It is an **abstract local player subsystem**. It derives from `ULimenLocalPlayerStorageSubsystem`, so each local player has its own instance and its own setting objects. The module ships no concrete subclass. You create one per group of settings and decide which [setting classes](limen-modular-settings-system-setting-types.md) it instantiates.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ULimenModularSettingsSubsystem`](limen-modular-settings-api-ulimen-modular-settings-subsystem.md) | Registry, save trigger, reset operations, reapply on controller and pawn changes, and change relay. |
 [`ULimenModularSettingsSubsystemDeveloperSettings`](limen-modular-settings-api-ulimen-modular-settings-subsystem-developer-settings.md) | Abstract `Config="Limen"` base for the Project Settings page that lists the setting classes. |
 [`ULimenSetting`](limen-modular-settings-api-ulimen-setting.md) | The managed item. |
 [`ULimenSettingsSaveData`](limen-modular-settings-api-ulimen-settings-save-data.md) | Empty `ULimenStorageSaveData` subclass intended as the save container for settings. |
 [`ULimenModularSettingListener`](limen-modular-settings-api-ulimen-modular-setting-listener.md) | Actor component for player controllers that forwards applied-setting notifications, optionally filtered. |
 `FLimenListenedSetting` | One filter entry of the listener: a setting class and a subsystem class. |
 `ULimenLocalPlayerStorageSubsystem` | Base class from `LimenStorage`. Provides `AddItem`, `GetItem`, `GetItems`, the category queries, and `Save`. |

<!-- TODO: verify how ULimenSettingsSaveData is selected by the LimenStorage base class; nothing in this module references it beyond a forward declaration -->

### Developer settings

| Property | Type | Default | Meaning for your subclass |
| :--- | :--- | :--- | :--- |
| `bUseSubsystem` | `bool` | `false` | Whether the subsystem should be used. |
| `SettingsList` | `TArray` of `TSoftClassPtr` to `ULimenSetting` | empty | Classes to instantiate. |
| `bEnableSavesInEditor` | `bool` | `false` | Whether to persist while running in the editor. Exists only with `WITH_EDITORONLY_DATA`. |

The base `ULimenModularSettingsSubsystem` **does not read any of these**. Your subclass has to consult them in `ShouldCreateSubsystem`, `LoadDefaultSettingsList`, and `UseStorageInEditor`.

The class appears under **Project Settings, Game** with the section name `Modular Settings`. Set a different `SectionName` in each subclass so that the sections can be told apart.

## Lifecycle & Data Flow

### 1. Initialization

`ShouldCreateSubsystem` returns `false` if the storage base class refuses, and on dedicated servers.

`Initialize` then runs these steps:

1. `LoadDefaultSettingsList()` (your code) creates each setting, calls `InitializeSetting(this)`, and registers it with `AddItem`. Each setting applies its default value at this point.
2. `Super::Initialize` initializes the storage. In editor builds this step runs only if `UseStorageInEditor()` returns `true`.
3. The subsystem subscribes to `OnSettingApplied` of every registered setting.
4. It calls `NotifySubsystemInitialized(this)` on every registered setting.

Items added after `Initialize` are not subscribed, so applying them neither saves nor raises the subsystem's `OnSettingUpdated`.

<!-- TODO: verify whether LimenStorage loads saved data synchronously inside Super::Initialize; this decides whether applies made while loading are relayed by step 3 -->

### 2. Runtime Execution

#### Applying and saving

```text
ULimenSetting::ApplySetting
  -> OnSettingApplied
  -> ULimenModularSettingsSubsystem::SettingApplied
       -> Save()
       -> OnSettingUpdated (subsystem)
```

<note>

The subsystem's `OnSettingUpdated` fires when a setting is **applied**, not when its value is edited. To follow unapplied edits, subscribe to the setting's own `OnSettingUpdated`.

</note>

Every apply saves. `ResetAllToDefault` therefore saves once per setting.

#### Reset and queries

| Function | Behavior |
| :--- | :--- |
| `ResetAllToDefault()` | For every setting, `SetDefaultValue()` then `ApplySetting()`. `CanEdit()` is not checked. |
| `ResetSettingToDefault(Class)` | The same for one setting. Does nothing if it is not registered. |
| `CanEditSetting(Class)` | `true` only if the setting is registered and its `CanEdit()` returns `true`. |
| `GetSetting(Class)` | The registered instance, or `nullptr`. A non-const template overload casts to the requested type. |
| `GetCurrentPlayerController()` | Template. The tracked controller, or `nullptr`. |
| `GetCurrentPlayerControllerPawn()` | Template. The tracked pawn, or `nullptr`. |

`CanEditSetting`, `ResetAllToDefault`, `ResetSettingToDefault`, and `GetSetting(Class)` are `BlueprintCallable`.

#### Player controller changes

`PlayerControllerChanged(NewPlayerController)`:

1. Calls `Super` and stores a weak pointer to the controller. It stops here if the controller is null.
2. Calls `ReapplySetting()` on each setting whose `ShouldReApplyOnPlayerControllerChange()` returns `true`.
3. Broadcasts `OnPlayerControllerChanged`.
4. Binds `PawnChanged` to the controller's `OnPossessedPawnChanged`.
5. Calls `PawnChanged` with the controller's current pawn.

The tracked pawn is updated only in step 5. During steps 2 and 3, `GetCurrentPlayerControllerPawn()` still refers to the earlier pawn, if any.

#### Pawn changes

`PawnChanged(OldPawn, NewPawn)` stores the new pawn and stops if it is null. Otherwise it calls `ReapplySetting()` on each setting whose `ShouldReApplyOnPawnChange()` returns `true` and broadcasts `OnPawnChanged`. Unpossessing raises no notification.

<note>

Reapplying pushes the **applied** value. A change the player has not applied stays pending, and nothing is saved. See [Reapplying](limen-modular-settings-system-setting-types.md).

</note>

#### Setting listener component

`ULimenModularSettingListener` is a `BlueprintSpawnableComponent` with ticking disabled. Its owner must be an `APlayerController`. It rebroadcasts subsystem notifications through its own `OnSettingUpdated`, a native delegate that Blueprint cannot bind.

`Activate`:

1. Calls `Super`. It continues only if the component is active, the owner is a player controller with a local player, and nothing is bound yet.
2. With an empty `SettingsToListen`, it binds to the one subsystem returned by `GetSubsystem<ULimenModularSettingsSubsystem>()`.
3. Otherwise it binds to each distinct subsystem named in the list. Entries without a `SubsystemClass`, or with no live subsystem, are skipped.

On each notification the component forwards the setting if the list is empty, or if an entry matches: the setting `IsA` its `SettingClass` (child classes included) **and** the owning subsystem `IsA` its `SubsystemClass`. An entry with either field unset never matches.

`Deactivate` removes all bindings, so a later `Activate` binds again. If the controller had no local player at activation, call `Activate` again once it has one.

The constructor does not enable auto activation. Call `Activate()`, for example in the controller's `BeginPlay`.

### 3. Teardown

`Deinitialize` removes the subsystem from `FWorldDelegates::OnPostWorldInitialization`, calls `Save()`, and calls `Super::Deinitialize`. In editor builds the `Super` call again depends on `UseStorageInEditor()`, but `Save()` is called in both cases. So is the `Save()` made on each apply.

<!-- TODO: verify that Save() writes nothing when storage was never initialized (editor with UseStorageInEditor false) -->

## Decoupling & Extension Points

| Member | Purpose |
| :--- | :--- |
| `LoadDefaultSettingsList` | Required. Decide which settings exist and create them. |
| `UseStorageInEditor` | Required. Control persistence in editor builds. |
| `ShouldCreateSubsystem` | Add your own creation condition. Call `Super`. |
| `PlayerControllerChanged`, `PawnChanged` | React to possession changes. Call `Super`. |
| `SettingApplied` | Replace or extend the save-and-relay step. |
| `OnSettingUpdated`, `OnPlayerControllerChanged`, `OnPawnChanged` | Native multicast delegates for observers. |
| `ULimenModularSettingListener::SettingUpdated` | Change how the component filters or forwards notifications. |

`LoadDefaultSettingsList` and `UseStorageInEditor` are declared with `PURE_VIRTUAL`. A subclass that omits one compiles, but raises a fatal error when it is called: at initialization for `LoadDefaultSettingsList`, and at initialization in editor builds for `UseStorageInEditor`.

## Limitations & Edge Cases

* The base class does not guard against duplicate entries in your settings list.
* `PlayerControllerChanged` does not unbind `PawnChanged` from the previous controller. If that controller survives and possesses another pawn, the subsystem tracks that pawn.
* A null controller clears the tracked controller but not the tracked pawn.
* An unfiltered listener observes only one subsystem. With several concrete subsystems, list them in `SettingsToListen`.
* No subsystem exists on a dedicated server, so always null-check the lookup.
* Settings are local to a player. The module contains no replication code.

## Related
* [Quick Start: Settings Subsystem](limen-modular-settings-quickstart-settings-subsystem.md)
* [Setting Types](limen-modular-settings-system-setting-types.md)
* [Settings Widgets](limen-modular-settings-system-settings-widgets.md)
* [Module Overview](limen-modular-settings-overview.md)
