# ULimenAbilityComponent

 | |
 :--- | :--- |
 **Module** | `LimenAbilitySystem` |
 **Header** | `#include "Components/LimenAbilityComponent.h"` |
 **Inherits** | `UActorComponent` |
 **Reflection** | `UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent, DeprecationMessage="ULimenAbilityComponent is deprecated. Use Unreal's Gameplay Ability System framework instead."))` |

## Purpose & Role

`ULimenAbilityComponent` is the actor-owned manager for Limen ability and attribute UObjects. Its configured soft class lists are loaded synchronously on authority, instantiated as subobjects, initialized with the owning actor, kept in Fast Arrays, and registered for replicated-subobject replication. It exposes typed and class-based lookup, runtime addition, readiness notification, and bulk deactivation/destruction.

The component is not a subsystem and does not use Unreal's Gameplay Ability System. It disables its own ticking, replicates by default, auto-activates, and uses the registered subobject list. Its setup and cleanup paths are authority-only; a non-authority instance waits for replicated array contents and replicated server counts before its client readiness callbacks can fire.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `AbilityClasses` | `TArray<TSoftClassPtr<ULimenAbilityBase>>` | Empty | `EditDefaultsOnly, Category="Limen"` | Ability classes the component loads and instantiates during activation. Classes are soft references in configuration, then loaded synchronously during instantiation. |
 `AttributeClasses` | `TArray<TSoftClassPtr<ULimenAttributeBase>>` | Empty | `EditDefaultsOnly, Category="Limen"` | Attribute classes loaded and instantiated during activation. |

The private `Abilities` and `Attributes` Fast Arrays and authoritative object counts are transient replicated state. The counts use push-model RepNotify registration and are marked dirty when the configured arrays are instantiated, destroyed, or extended at runtime. Readiness/load/instantiation flags are private, non-reflected implementation state.

## Functions

### `ULimenAbilityComponent`

```cpp
explicit ULimenAbilityComponent(const FObjectInitializer& InObjectInitializer = FObjectInitializer::Get());
```
* **Specifiers:** `C++ only`
* **Behavior:** Disables component ticking, enables replication by default, enables auto-activation and registered-subobject replication, initializes load flags false, and sets authoritative array counts to `-1`.

### `GetLifetimeReplicatedProps`

```cpp
virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
```
* **Specifiers:** `C++ only`
* **Behavior:** Calls the superclass and registers both Fast Arrays and both authoritative counts for replication. The counts use push-model parameters and RepNotify callbacks; arrays use `REPNOTIFY_OnChanged`.

### `EndPlay`

```cpp
virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
```
* **Specifiers:** `C++ only`
* **Behavior:** Calls the superclass, then on authority deactivates and destroys all abilities and attributes. Non-authority instances do not run this explicit cleanup path.

### `Activate`

```cpp
virtual void Activate(bool bReset = false) override;
```
* **Specifiers:** `C++ only`
* **Parameters:** `bReset` requests destruction of existing objects before rebuilding.
* **Behavior:** Calls the superclass and returns for non-authority owners or non-game worlds. If resetting, destroys both collections; instantiates each collection if it has not already been instantiated; initializes abilities and attributes; then executes `OnAbilityComponentReady` if bound. Class loading/instantiation occurs on the authoritative side.

### `Deactivate`

```cpp
virtual void Deactivate() override;
```
* **Specifiers:** `C++ only`
* **Behavior:** Checks owner authority, deactivates all abilities and attributes, then calls the superclass. Attribute deactivation freezes and deinitializes entries; it does not remove them from the arrays.

### `AddAbilityClass`

```cpp
void AddAbilityClass(const TSubclassOf<ULimenAbilityBase>& AbilityClass);
template<typename T>
void AddAbilityClass();
```
* **Specifiers:** `C++ only`
* **Parameters:** The non-template overload takes a non-null ability class; the template overload requires `T` to derive from `ULimenAbilityBase`.
* **Behavior:** Checks the class and appends it to the configured soft class list. It does not instantiate or initialize an ability immediately.

### `AddAttributeClass`

```cpp
void AddAttributeClass(const TSubclassOf<ULimenAttributeBase>& AttributeClass);
template<typename T>
void AddAttributeClass();
```
* **Specifiers:** `C++ only`
* **Parameters:** The non-template overload takes a non-null attribute class; the template overload requires `T` to derive from `ULimenAttributeBase`.
* **Behavior:** Checks the class and appends it to the configured soft class list. It does not instantiate or initialize an attribute immediately.

### `AddAbility`

```cpp
ULimenAbilityBase* AddAbility(const TSubclassOf<ULimenAbilityBase>& AbilityClass);
template<typename T>
T* AddAbility();
```
* **Specifiers:** The non-template method is `C++ only`; the template is inline C++.
* **Parameters:** The class overload checks for a non-null ability class; the typed overload requires `T` to derive from `ULimenAbilityBase`.
* **Returns:** The newly created ability (cast to `T` for the template overload), or `nullptr` when the owner does not have authority.
* **Behavior:** Checks the class, returns `nullptr` for a non-authoritative owner, appends the class to `AbilityClasses`, creates an object with this component as outer, initializes it with the owner, registers it through `AddReplicatedSubObject`, appends and dirties a Fast Array entry, and updates/marks the authoritative count when that count has already been initialized.

### `AddAttribute`

```cpp
ULimenAttributeBase* AddAttribute(const TSubclassOf<ULimenAttributeBase>& AttributeClass);
template<typename T>
T* AddAttribute();
```
* **Specifiers:** The non-template method is `C++ only`; the template is inline C++.
* **Parameters:** The class overload checks for a non-null attribute class; the typed overload requires `T` to derive from `ULimenAttributeBase`.
* **Returns:** The newly created attribute (cast to `T` for the template overload), or `nullptr` when the owner does not have authority.
* **Behavior:** Checks the class, returns `nullptr` for a non-authoritative owner, appends the class to `AttributeClasses`, creates an object with this component as outer, initializes it with the owner, registers it through `AddReplicatedSubObject`, appends and dirties a Fast Array entry, and updates/marks the authoritative count when that count has already been initialized.

### `IsReadyForGameplay`

```cpp
bool IsReadyForGameplay() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Ability Component")`
* **Returns:** `bAbilitiesLoaded && bAttributesLoaded`. It does not independently compare authoritative counts or verify that every pointer is non-null.

### `DeactivateAllAbilities`

```cpp
void DeactivateAllAbilities();
```
* **Specifiers:** `C++ only`
* **Behavior:** Checks owner authority, then for every non-null ability requests forced deactivation and calls `Deinitialize(GetOwner())`. It leaves entries in the array.

### `DestroyAllAbilities`

```cpp
void DestroyAllAbilities();
```
* **Specifiers:** `C++ only`
* **Behavior:** Checks authority; for each non-null entry requests forced deactivation, deinitializes it, removes it from replicated subobjects, and clears the entry. Then empties the array, marks the array dirty, and clears the instantiated flag. UObject garbage collection is left to Unreal.

### `DeactivateAllAttributes`

```cpp
void DeactivateAllAttributes();
```
* **Specifiers:** `C++ only`
* **Behavior:** Checks authority and calls `Deinitialize(GetOwner())` for each non-null attribute without removing its entry. `ULimenAttributeBase::Deinitialize` disables ticking, clears its recharge timer and owner references, marks it uninitialized, and freezes it by deactivation.

### `DestroyAllAttributes`

```cpp
void DestroyAllAttributes();
```
* **Specifiers:** `C++ only`
* **Behavior:** Checks authority; deinitializes each non-null attribute (which freezes it by deactivation), removes it from replicated subobjects, and resets its entry. Then empties and marks the array dirty and clears the instantiated flag. The component leaves UObject collection to Unreal's garbage collector.

### `GetAbility` by class

```cpp
ULimenAbilityBase* GetAbility(const TSubclassOf<ULimenAbilityBase> AbilityClass,
    const FName& DevelopmentName = NAME_None) const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Abilities", meta=(DeterminesOutputType="AbilityClass"))`
* **Parameters:** Class to match and optional storage development name. `NAME_None` disables the name filter.
* **Returns:** The first non-null entry whose class is `IsA(AbilityClass)` and whose development name matches, or `nullptr` when no match is found or the class is empty.

### `GetAbility<T>` by development name

```cpp
template<typename AbilityClass = ULimenAbilityBase>
AbilityClass* GetAbility(const FName& DevelopmentName = NAME_None);
```
* **Specifiers:** `C++ only`
* **Behavior:** Compile-time asserts that the type derives from `ULimenAbilityBase`, queries the class overload using `AbilityClass::StaticClass()`, and casts the result.

### `GetAbility<T>` by class and name

```cpp
template<typename AbilityClass>
AbilityClass* GetAbility(const TSubclassOf<ULimenAbilityBase>& AbilityClassPtr,
    const FName& DevelopmentName = NAME_None);
```
* **Specifiers:** `C++ only`
* **Behavior:** Compile-time asserts the requested return type derives from `ULimenAbilityBase`, queries by supplied class/name, and casts the result to that type.

### `GetAttribute` by class

```cpp
ULimenAttributeBase* GetAttribute(const TSubclassOf<ULimenAttributeBase> AttributeClass,
    const FName& DevelopmentName = NAME_None) const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Abilities", meta=(DeterminesOutputType="AttributeClass"))`
* **Parameters:** Class to match and optional development name; `NAME_None` disables name matching.
* **Returns:** The first non-null attribute whose class is `IsA(AttributeClass)` and whose optional development name matches, or `nullptr` if not found/class is empty.

### `GetAttribute<T>` by development name

```cpp
template<typename AttributeClass = ULimenAttributeBase>
AttributeClass* GetAttribute(const FName& DevelopmentName = NAME_None) const;
```
* **Specifiers:** `C++ only`
* **Behavior:** Compile-time asserts that the type derives from `ULimenAttributeBase`, queries using its static class and the optional name, and casts the result.

### `GetAttribute<T>` by class and name

```cpp
template<typename AttributeClass>
AttributeClass* GetAttribute(const TSubclassOf<ULimenAttributeBase>& AttributeClassPtr,
    const FName& DevelopmentName = NAME_None) const;
```
* **Specifiers:** `C++ only`
* **Behavior:** Compile-time asserts the requested return type derives from `ULimenAttributeBase`, queries by the supplied class/name, and casts the result.

### `GetAbilities`

```cpp
TArray<ULimenAbilityBase*> GetAbilities() const;
```
* **Specifiers:** `C++ only`
* **Returns:** A new pointer array with one element for each ability entry. The implementation does not filter null entries.

### `GetAttributes`

```cpp
TArray<ULimenAttributeBase*> GetAttributes() const;
```
* **Specifiers:** `C++ only`
* **Returns:** A new pointer array with one element for each attribute entry; null entries are not filtered.

### `InitializeAbilityDependency<T>`

```cpp
template<typename AbilityClass = ULimenAbilityBase>
void InitializeAbilityDependency();
```
* **Specifiers:** `C++ only`
* **Behavior:** Requires `AbilityClass` to derive from `ULimenAbilityBase`; if the corresponding ability is found and not initialized, calls `Initialize(Cast<APawn>(GetOwner()))`. The owner therefore must cast to `APawn` for initialization to succeed.

### `InitializeAttributeDependency<T>`

```cpp
template<typename AttributeClass = ULimenAttributeBase>
void InitializeAttributeDependency();
```
* **Specifiers:** `C++ only`
* **Behavior:** Requires `AttributeClass` to derive from `ULimenAttributeBase`; if the corresponding attribute is found and not initialized, calls `Initialize(Cast<APawn>(GetOwner()))`. The owner therefore must cast to `APawn` for initialization to succeed.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `OnAbilityComponentReady` | `FAbilityComponentReady(ULimenAbilityComponent* AbilityComponent)` | On authority after `Activate` has instantiated and initialized both collections; on clients when a count RepNotify updates the loaded flags from not-ready to ready (both Fast Array sizes equal their authoritative counts). A later transition back to ready can invoke it again. |

`FAbilityComponentReady` is a native single-cast delegate (`DECLARE_DELEGATE_OneParam`), not a Blueprint-assignable property.

## Lifecycle & Usage Notes

Add the component to an actor and set the ability/attribute class lists. On authority in a game world, auto-activation instantiates and initializes configured classes; the component creates each object with itself as outer, registers it as a replicated subobject, and uses Fast Array entries for collection replication. Client readiness is recalculated by the replicated-count RepNotify handlers: each handler compares both received array sizes with their authoritative counts, updates both loaded flags, and broadcasts only on a not-ready-to-ready transition. If a count notification is processed while its matching Fast Array entries have not arrived, there is no Fast Array callback that retries this readiness check.

Runtime `AddAbility` and `AddAttribute` are authority-only, return `nullptr` on clients, and register new objects as replicated subobjects as well as dirtying their Fast Array entries. They append the class to the configured class list; after a reset, the collection is rebuilt from that list. Do not call either method before the first activation and then activate without reset: the add creates an array entry while the instantiated flag is still false, so `InstantiateAbilities`/`InstantiateAttributes` encounters its empty-array check and asserts. `Deactivate()` deinitializes attributes, which leaves them frozen by deactivation until they are initialized again; explicit attribute freezing persists independently. The component declares no input RPC, so callers must forward player requests to authority.

The readiness delegate can be bound from native code. A basic lookup after readiness uses:

```cpp
#include "Components/LimenAbilityComponent.h"
#include "Attributes/LimenStaminaAttribute.h"

if (ULimenAbilityComponent* AbilityComponent = FindComponentByClass<ULimenAbilityComponent>())
{
    if (AbilityComponent->IsReadyForGameplay())
    {
        if (ULimenStaminaAttribute* Stamina = AbilityComponent->GetAttribute<ULimenStaminaAttribute>())
        {
            Stamina->ModifyValueBy(-10.f);
        }
    }
}
```

This snippet belongs in an `AActor` method. Do not treat `IsReadyForGameplay()` as a server-count validation call; it only reports the component's loaded flags.

<!-- BUG: Calling AddAbility or AddAttribute before the first activation leaves the instantiated flag false with a non-empty array; a later Activate(false) reaches InstantiateAbilities/InstantiateAttributes' empty-array check and asserts. -->
<!-- BUG: Client readiness is only reevaluated from the server-count RepNotify handlers; if the Fast Array entries have not arrived when those handlers run, the empty Fast Array item callbacks do not retry readiness. -->

## Related
* [Ability Component System](limen-ability-system-system-ability-component.md)
* [Quick Start: Ability Component](limen-ability-system-quickstart-ability-component.md)
* [FAbilityArray](limen-ability-system-api-f-ability-array.md)
* [FAttributeArray](limen-ability-system-api-f-attribute-array.md)
* [ULimenAbilityBase](limen-ability-system-api-ulimen-ability-base.md)
* [ULimenAttributeBase](limen-ability-system-api-ulimen-attribute-base.md)