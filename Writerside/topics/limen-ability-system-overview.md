# LimenAbilitySystem Module

`LimenAbilitySystem` is a runtime module in the [LimenCore](limen-core-overview.md) plugin and loads in the `Default` phase. It gives an actor a replicated `ULimenAbilityComponent` that creates and owns ability objects and attribute meters (health, stamina, or your own). It also ships a sprint ability and Behavior Tree nodes that drive abilities and read attributes.

The module is independent of Unreal's Gameplay Ability System. Its abilities and attributes are plain `UObject` subclasses that derive from `ULimenStorageItem` and tick themselves as `FTickableGameObject`.

<warning>
<p><code>ULimenAbilityComponent</code> is marked deprecated in its header comment and <code>DeprecationMessage</code> metadata, in favor of Unreal's Gameplay Ability System. It is the only class in this module that creates and manages abilities and attributes, so weigh this before starting new work on it.</p>
</warning>

The authority model is the main thing to understand before using it: abilities and attributes are **initialized, ticked, and changed on the server**. Clients receive the objects, attribute values, and each active ability's active state. The module declares no server RPC, so your game code must forward player input to the server.

## Dependencies

| Visibility | Modules |
| :--- | :--- |
| Public | `Core`, `AIModule`, `LimenStorage`, `LimenSaveSystem`, `LimenCore` |
| Private | `CoreUObject`, `Engine`, `Slate`, `SlateCore`, `NetCore`, `LimenLocomotion` |

Add the module to your own `.Build.cs`:

```csharp
PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "NetCore", "LimenAbilitySystem" });
```

`NetCore` is listed because the public header `Components/LimenAbilityComponent.h` includes `Net/Serialization/FastArraySerializer.h`, while this module depends on `NetCore` only privately.

The module's sources include headers from `LimenStorage` (`LimenStorageItem.h`) and `LimenCore` (`Network/LimenNetworkUtils.h`, `BlueprintLibraries/LimenCoreStatics.h`). None of them include a header from `LimenSaveSystem` or `LimenLocomotion`.

## Module Startup

`FLimenAbilitySystemModule::StartupModule()` and `ShutdownModule()` are empty. The module registers no subsystem, console command, or delegate by hand. Everything starts from the component you add to an actor.

## Systems

| System | What it covers | Quick Start |
| :--- | :--- | :--- |
| [Ability Component](limen-ability-system-system-ability-component.md) | Creation, ownership, lookup, replication, client readiness, and teardown of abilities and attributes. | [Quick Start](limen-ability-system-quickstart-ability-component.md) |
| [Abilities](limen-ability-system-system-abilities.md) | Ability base classes, activation, delay, cooldown, events, the sprint ability, and the attack-ability interface. | [Quick Start](limen-ability-system-quickstart-abilities.md) |
| [Attributes](limen-ability-system-system-attributes.md) | Bounded replicated meters with recharge, freezing, and change delegates. | [Quick Start](limen-ability-system-quickstart-attributes.md) |
| [Behavior Tree Integration](limen-ability-system-system-behavior-tree-integration.md) | Tasks that activate and deactivate abilities, and services that copy ability and attribute state to the blackboard. | [Quick Start](limen-ability-system-quickstart-behavior-tree-integration.md) |

## Public Types

| Area | Types |
| :--- | :--- |
| Component | [`ULimenAbilityComponent`](limen-ability-system-api-ulimen-ability-component.md), [`FAbilityArray`](limen-ability-system-api-f-ability-array.md), [`FAbilityArrayItem`](limen-ability-system-api-f-ability-array-item.md), [`FAttributeArray`](limen-ability-system-api-f-attribute-array.md), [`FAttributeArrayItem`](limen-ability-system-api-f-attribute-array-item.md) |
| Abilities | [`ULimenAbilityBase`](limen-ability-system-api-ulimen-ability-base.md), [`ULimenActiveAbility`](limen-ability-system-api-ulimen-active-ability.md), [`ULimenPassiveAbility`](limen-ability-system-api-ulimen-passive-ability.md), [`ULimenVariableMovementAbility`](limen-ability-system-api-ulimen-variable-movement-ability.md), [`ULimenAttackAbilityInterface`](limen-ability-system-api-ulimen-attack-ability-interface.md) / [`ILimenAttackAbilityInterface`](limen-ability-system-api-ilimen-attack-ability-interface.md) |
| Attributes | [`ULimenAttributeBase`](limen-ability-system-api-ulimen-attribute-base.md), [`ULimenHealthAttribute`](limen-ability-system-api-ulimen-health-attribute.md), [`ULimenStaminaAttribute`](limen-ability-system-api-ulimen-stamina-attribute.md) |
| Behavior Tree | [`UBTTask_LimenActivateAbility`](limen-ability-system-api-ubt-task-limen-activate-ability.md), [`UBTTask_LimenDeactivateAbility`](limen-ability-system-api-ubt-task-limen-deactivate-ability.md), [`UBTService_ReadAbilityState`](limen-ability-system-api-ubtservice-read-ability-state.md), [`UBTService_ReadAttributeValue`](limen-ability-system-api-ubtservice-read-attribute-value.md), [`UBTService_CompareAttributeValue`](limen-ability-system-api-ubtservice-compare-attribute-value.md), [`EReadAttributeMethod`](limen-ability-system-api-e-read-attribute-method.md) |
| Module | [`FLimenAbilitySystemModule`](limen-ability-system-api-flimen-ability-system-module.md) |

The header `LimenAbilityComponentTemplateDeclarations.h` is empty.

## Known Issues

Read these before using the module. Each system page has the details.

* A change that moves an attribute to zero or its maximum does not fire `OnAttributeChanged` on the server, does not start the recharge delay, and is not checked against the freeze range. See [Attributes](limen-ability-system-system-attributes.md).
* Calling `AddAbility` or `AddAttribute` while nothing is instantiated, then `Activate(false)`, triggers an assertion. See [Ability Component](limen-ability-system-system-ability-component.md).
* `Server` RPCs declared on ability or attribute subclasses do not run in standalone, and `Client` RPCs do not run for a listen-server host. See [Abilities](limen-ability-system-system-abilities.md).
* `ShouldForcefullyDeactivate()` stays `true` after `Disable()` and `Enable()`.
* The code uses APIs that appear to need Unreal Engine 5.5 or later (`FValueOrBBKey_Float` and `EAutomationTestFlags_ApplicationContextMask`), while `LimenCore.uplugin` names 5.3.

<!-- BUG: BTService_CompareAttributeValue.h (FValueOrBBKey_Float) and the module tests (EAutomationTestFlags_ApplicationContextMask) use UE 5.5+ APIs, but LimenCore.uplugin names 5.3 -->
<!-- TODO: verify which engine version the project actually builds with -->

## Automation Tests

The tests in `Private/Tests` compile only with `WITH_DEV_AUTOMATION_TESTS`.

| Test | What it checks |
| :--- | :--- |
| `Limen.AbilitySystem.Active.OwnerWorld` | World resolution and ticking across initialize and deinitialize. |
| `Limen.AbilitySystem.Active.SustainedCooldown` | Sustained activation, cooldown, and reinitialization. |
| `Limen.AbilitySystem.Active.DelayedCancellation` | Cancelling a delayed activation through `Disable()` and teardown. |
| `Limen.AbilitySystem.Active.OneShotAndStartDisabled` | One-shot abilities, zero cooldown, and `bStartEnabled`. |
| `Limen.AbilitySystem.Attributes.ValueLimits` | Clamping and freezing. |
| `Limen.AbilitySystem.Attributes.ModifyMaximum` | Absolute changes to the maximum. |
| `Limen.AbilitySystem.Attributes.ModifyMaximumPercentage` | Percentage changes to the maximum. |
| `Limen.AbilitySystem.Attributes.SafeModifyOverflow` | The overflow returned by `SafeModifyValueBy`. |

The tests do not cover the component, replication, the sprint ability, or the Behavior Tree nodes.
