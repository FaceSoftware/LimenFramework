# ULimenAbilityBase

 | |
 :--- | :--- |
 **Module** | `LimenAbilitySystem` |
 **Header** | `#include "Abilities/LimenAbilityBase.h"` |
 **Inherits** | `ULimenStorageItem`, `FTickableGameObject` |
 **Reflection** | `UCLASS(Abstract)` |

## Purpose & Role

`ULimenAbilityBase` is the abstract base for ability objects owned and initialized by `ULimenAbilityComponent`. It associates an ability instance with an actor and the actor's ability component, supplies a world context, and makes the object tickable without requiring a component tick. Derive from it for passive behavior; derive from `ULimenActiveAbility` when activation, cancellation, and cooldown state are needed.

The base class does not replicate ability state by itself. It reports network support and routes its network functions through the owning actor's net driver, allowing derived network functions to use that actor's network context. The component owns the object and is responsible for initialization and cleanup.

## Properties

This class declares no public or protected properties. Its owner and component references are weak pointers; initialization state and forced-deactivation state are private.

## Functions

### `ULimenAbilityBase`

```cpp
ULimenAbilityBase();
```
* **Specifiers:** `C++ only`
* **Behavior:** Starts with tick type `Never`, no owner, and both initialization and forced-deactivation flags false. Non-class-default instances switch to conditional ticking in `PostInitProperties()`.

### `PostInitProperties`

```cpp
virtual void PostInitProperties() override;
```
* **Specifiers:** `C++ only`
* **Behavior:** Calls the superclass, then on non-class-default instances checks for the game thread and sets the tick type to `Conditional`.

### `GetWorld`

```cpp
virtual UWorld* GetWorld() const override;
```
* **Specifiers:** `C++ only`
* **Returns:** The initialized owner's world, or `nullptr` if the weak owner reference is invalid.

### `IsSupportedForNetworking`

```cpp
virtual bool IsSupportedForNetworking() const override;
```
* **Specifiers:** `C++ only`
* **Returns:** Always `true`.

### `GetFunctionCallspace`

```cpp
virtual int32 GetFunctionCallspace(UFunction* Function, FFrame* Stack) override;
```
* **Specifiers:** `C++ only`
* **Parameters:** `Function` supplies the RPC flags; `Stack` is accepted for the UObject override.
* **Returns:** Local or remote callspace according to the function flags and the owning actor's net driver. Static and non-network functions are local; a server multicast executes locally and remotely, while a client multicast is local.
* **Behavior:** Resolves the topmost super-function before checking network flags. With no valid server net-driver context, it follows the non-authority branch.

### `CallRemoteFunction`

```cpp
virtual bool CallRemoteFunction(UFunction* Function, void* Parameters, FOutParmRec* OutParms, FFrame* Stack) override;
```
* **Specifiers:** `C++ only`
* **Parameters:** RPC function, parameter buffer, out-parameter chain, and script frame passed to the actor's net driver.
* **Returns:** `false` if the function, owner, or owner's net driver is unavailable; otherwise processes the remote function through the owner and returns `true`.

### `Initialize`

```cpp
virtual void Initialize(AActor* InOwner);
```
* **Specifiers:** `C++ only`
* **Parameters:** `InOwner` must be non-null; a check enforces this.
* **Behavior:** Stores the owner weakly, finds its `ULimenAbilityComponent`, clears the forced-deactivation flag, and marks the ability initialized. The component calls this after creating the instance.

### `IsInitialized`

```cpp
bool IsInitialized() const;
```
* **Specifiers:** `C++ only`
* **Returns:** Whether `Initialize` has marked this instance initialized.

### `Deinitialize`

```cpp
virtual void Deinitialize(AActor* InOwner);
```
* **Specifiers:** `C++ only`
* **Parameters:** `InOwner` is present for the lifecycle override; the implementation does not use it.
* **Behavior:** Clears initialized and forced-deactivation state, then resets the weak component and owner references.

### `ForceDeactivateAbility`

```cpp
virtual void ForceDeactivateAbility();
```
* **Specifiers:** `C++ only`
* **Behavior:** Marks forced deactivation as requested. The base implementation does not otherwise stop behavior; active subclasses implement the actual stop.

### `ShouldForcefullyDeactivate`

```cpp
bool ShouldForcefullyDeactivate() const;
```
* **Specifiers:** `C++ only`
* **Returns:** The forced-deactivation request flag.

### `Tick`

```cpp
virtual void Tick(float DeltaTime) override;
```
* **Specifiers:** `C++ only`
* **Parameters:** `DeltaTime` is the elapsed frame time.
* **Behavior:** Empty base hook for derived abilities.

### `GetTickableTickType`

```cpp
virtual ETickableTickType GetTickableTickType() const override final;
```
* **Specifiers:** `C++ only`
* **Returns:** `Never` for class-default objects; otherwise `Conditional`.

### `IsTickable`

```cpp
virtual bool IsTickable() const override final;
```
* **Specifiers:** `C++ only`
* **Returns:** Whether the ability is initialized.

### `GetStatId`

```cpp
virtual TStatId GetStatId() const override final;
```
* **Specifiers:** `C++ only`
* **Returns:** The `ULimenAbilityBase` cycle stat in `STATGROUP_Tickables`.

### `IsTickableWhenPaused`

```cpp
virtual bool IsTickableWhenPaused() const override final;
```
* **Specifiers:** `C++ only`
* **Returns:** Always `false`.

### `IsTickableInEditor`

```cpp
virtual bool IsTickableInEditor() const override final;
```
* **Specifiers:** `C++ only`
* **Returns:** Always `false`.

### `GetTickableGameObjectWorld`

```cpp
virtual UWorld* GetTickableGameObjectWorld() const override final;
```
* **Specifiers:** `C++ only`
* **Returns:** The result of `GetWorld()`; therefore `nullptr` when the owner is unavailable.

### `GetOwnerAbilityComponent`

```cpp
ULimenAbilityComponent* GetOwnerAbilityComponent() const;
```
* **Specifiers:** `C++ only`, protected
* **Returns:** The stored managing component, or `nullptr` after its weak reference expires or the ability is deinitialized.

### `GetOwner`

```cpp
AActor* GetOwner() const;
```
* **Specifiers:** `C++ only`, protected
* **Returns:** The stored owning actor, or `nullptr` when its weak reference is invalid.

### `GetOwner<T>`

```cpp
template<typename T>
T* GetOwner() const;
```
* **Specifiers:** `C++ only`, protected
* **Behavior:** Compile-time asserts that `T` derives from `AActor`, then casts the owner to `T`; returns `nullptr` if the cast fails.

### `BP_OnAbilityActivated`

```cpp
void BP_OnAbilityActivated(AController* Controller, APawn* Pawn);
```
* **Specifiers:** `BlueprintImplementableEvent`, `BlueprintCosmetic`, protected
* **Parameters:** The controller and pawn supplied for the activation.
* **Behavior:** Blueprint hook invoked by `ULimenActiveAbility` after its native activation hook. It is cosmetic and has no C++ implementation in this class.

## Lifecycle & Usage Notes

The component creates the UObject with itself as the outer, calls `Initialize` with the owning actor, and deinitializes it during component cleanup. The weak owner references do not keep the actor or component alive. Tick runs only for initialized instances, does not run while paused or in the editor, and the base `Tick` is intentionally empty. Ability methods and lifecycle state are expected to be driven on the game thread.

## Related
* [Abilities System](limen-ability-system-system-abilities.md)
* [Quick Start: Abilities](limen-ability-system-quickstart-abilities.md)
* [ULimenActiveAbility](limen-ability-system-api-ulimen-active-ability.md)