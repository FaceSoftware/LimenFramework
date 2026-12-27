# ULimenAttributeBase

 | |
 :--- | :--- |
 **Module** | `LimenAbilitySystem` |
 **Header** | `#include "Attributes/LimenAttributeBase.h"` |
 **Inherits** | `ULimenStorageItem`, `FTickableGameObject` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenAttributeBase` represents a bounded numeric meter, such as health or stamina. It owns a current value and configurable minimum/maximum, supports absolute and percentage modifications, optional server-side recharge, optional freezing at a configured range, and native change/empty/full delegates. Derived classes customize defaults and may override the attribute hooks.

The current value, maximum, and recharge rate are replicated by the attribute UObject and their mutation paths mark the corresponding properties dirty for push-model replication; current value is also marked `SaveGame`. Tick and mutation paths are designed for authority-side gameplay. `ULimenAbilityComponent` supplies the owner and component references and keeps attributes as replicated subobjects. This is a lightweight custom meter, not an Unreal Gameplay Ability System attribute set.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `MinValue` | `float` | `0.f` | Protected `static constexpr` | Lower bound used by value mutation methods. |
 `RechargeRate` | `float` | `0.f` | `EditAnywhere, Category="Attribute", Replicated` | Units restored per second when recharge is enabled. |
 `bShouldFreezeWhenValueIsReached` | `bool` | `false` | `EditAnywhere, Category="Attribute"` | Enables automatic freezing when a changed value lies inside `FreezeRange`. |
 `FreezeRange` | `FFloatRange` | Default-constructed range | `EditAnywhere, Category="Attribute", EditCondition="bShouldFreezeWhenValueIsReached"` | Range checked after a current-value change; membership freezes subsequent value modifications. |
 `MaxValue` | `float` | `100.f` | `EditAnywhere, Category="Attribute", Replicated` | Upper bound consulted by bounded mutation methods and normalization. |
 `InitialValue` | `float` | `100.f` | `EditAnywhere, Category="Attribute"` | Value assigned by `Initialize()`. |
 `bLogValue` | `bool` | `false` | Editor-only `EditAnywhere, Category="Attribute"` | Enables per-tick value logging when `WITH_EDITORONLY_DATA` is compiled. |
 `RechargeDelay` | `FFloatRange` | `[0.f, 0.f]` | `EditAnywhere, Category="Attribute"` | Range from which a random delay is chosen after a non-recharge value update; recharge waits until its timer is inactive. |

The current value and owner/component references are private. `CurrentValue` is `SaveGame` and `ReplicatedUsing=OnRep_CurrentValue`.

## Functions

### `ULimenAttributeBase`

```cpp
ULimenAttributeBase();
```
* **Specifiers:** `C++ only`
* **Behavior:** Sets maximum and initial value to 100, recharge rate/current value to zero, freeze and initialization flags false, editor logging false where present, and recharge delay to `[0, 0]`. Tick starts disabled (`Never`).

### `GetLifetimeReplicatedProps`

```cpp
virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
```
* **Specifiers:** `C++ only`
* **Behavior:** Calls the superclass and registers `CurrentValue` (with `OnRep_CurrentValue`), `RechargeRate`, and `MaxValue` for replication using push-model parameters.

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
* **Behavior:** Chooses local/remote callspace from the RPC flags and the owning actor's net driver. Static and non-network functions execute locally; server multicast executes locally and remotely, while client multicast is local. The method inspects the topmost super-function for network flags.

### `CallRemoteFunction`

```cpp
virtual bool CallRemoteFunction(UFunction* Function, void* Parameters, FOutParmRec* OutParms, FFrame* Stack) override;
```
* **Specifiers:** `C++ only`
* **Returns:** `false` when the function, owner, or owner's net driver is unavailable; otherwise delegates remote processing to the owner's net driver with this attribute as the subobject and returns `true`.

### `HasAuthority`

```cpp
bool HasAuthority() const;
```
* **Specifiers:** `C++ only`
* **Returns:** The owner's authority when the owner reference is valid. Without a valid owner, returns true only for a game world with an auth game mode; otherwise false.

### `Initialize(AActor*)`

```cpp
virtual void Initialize(AActor* InOwner);
```
* **Specifiers:** `C++ only`
* **Parameters:** `InOwner` must be non-null; a check enforces this.
* **Behavior:** Stores the owner and its `ULimenAbilityComponent`, then calls the no-argument initialization overload.

### `Deinitialize`

```cpp
virtual void Deinitialize(AActor* InOwner);
```
* **Specifiers:** `C++ only`
* **Parameters:** `InOwner` is accepted but unused.
* **Behavior:** Clears the recharge-delay timer when a world is available, disables ticking, marks the attribute frozen by deactivation and uninitialized, then resets the weak owner and component references. The explicit `bIsFrozen` setting is retained.

### `Initialize()`

```cpp
virtual void Initialize();
```
* **Specifiers:** `C++ only`
* **Behavior:** Clears the deactivation freeze, applies `InitialValue` through `SetCurrentValueAs`, sets tick type to `Conditional`, and marks the attribute initialized. The setter does not clamp the value and does nothing if the attribute is explicitly frozen; this overload does not assign an owner/component.

### `IsInitialized`

```cpp
virtual bool IsInitialized() const;
```
* **Specifiers:** `C++ only`
* **Returns:** The private initialization flag.

### `Tick`

```cpp
virtual void Tick(float DeltaTime) override;
```
* **Specifiers:** `C++ only`
* **Parameters:** `DeltaTime` is elapsed frame time and is passed to `Recharge`.
* **Behavior:** Optionally logs the value in editor-data builds, checks authority, and when recharge rate exceeds `UE_SMALL_NUMBER` and the recharge-delay timer is inactive, brackets a call to `Recharge(DeltaTime)` with the recharge-update flag.

### `GetTickableTickType`

```cpp
virtual ETickableTickType GetTickableTickType() const override;
```
* **Specifiers:** `C++ only`
* **Returns:** `Conditional`.

### `IsTickable`

```cpp
virtual bool IsTickable() const override;
```
* **Specifiers:** `C++ only`
* **Returns:** True only for a non-class-default object that is initialized and has authority.

### `GetStatId`

```cpp
virtual TStatId GetStatId() const override;
```
* **Specifiers:** `C++ only`
* **Returns:** The attribute tick cycle stat in `STATGROUP_Tickables`.

### `IsTickableWhenPaused`

```cpp
virtual bool IsTickableWhenPaused() const override;
```
* **Specifiers:** `C++ only`
* **Returns:** Always `false`.

### `IsTickableInEditor`

```cpp
virtual bool IsTickableInEditor() const override;
```
* **Specifiers:** `C++ only`
* **Returns:** Always `false`.

### `GetTickableGameObjectWorld`

```cpp
virtual UWorld* GetTickableGameObjectWorld() const override;
```
* **Specifiers:** `C++ only`
* **Returns:** The object's `GetWorld()` result.

### `SetRechargeRate` / `GetRechargeRate`

```cpp
void SetRechargeRate(const float Value);
float GetRechargeRate() const;
```
* **Specifiers:** Both are `UFUNCTION(BlueprintCallable, Category="Limen|Attributes")`.
* **Parameters:** `Value` is assigned directly; there is no non-negative clamp.
* **Returns:** `GetRechargeRate` returns the configured rate.
* **Behavior:** Assigns the rate directly and marks `RechargeRate` dirty for replication. A rate above `UE_SMALL_NUMBER` is used by authoritative ticking; zero or negative rates do not recharge.

### `SetShouldFreezeWhenValueIsReached` / `ShouldFreezeWhenValueIsReached`

```cpp
void SetShouldFreezeWhenValueIsReached(const bool bShouldFreeze);
bool ShouldFreezeWhenValueIsReached() const;
```
* **Specifiers:** Both are `UFUNCTION(BlueprintCallable, Category="Limen|Attributes")`.
* **Behavior:** Setter assigns the option directly; getter returns it. The option is evaluated when current value changes.

### `SetFreezeRange` / `GetFreezeRange`

```cpp
void SetFreezeRange(const FFloatRange& NewRange);
const FFloatRange& GetFreezeRange() const;
```
* **Specifiers:** Both are `UFUNCTION(BlueprintCallable, Category="Limen|Attributes")`.
* **Behavior:** Store and expose the range used by the automatic freeze check; endpoints follow `FFloatRange::Contains` semantics.

### `SetInitialValue` / `GetInitialValue`

```cpp
void SetInitialValue(const float InInitialValue);
float GetInitialValue() const;
```
* **Specifiers:** Both are `UFUNCTION(BlueprintCallable, Category="Limen|Attributes")`.
* **Behavior:** Change and return the value used by a later call to `Initialize`; changing it does not immediately change the current value.

### `SetLogValue` / `IsLoggingValue`

```cpp
void SetLogValue(bool bInLogValue);
bool IsLoggingValue() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Attributes")`, compiled only with `WITH_EDITORONLY_DATA`.
* **Behavior:** Change and return the editor-only tick logging flag.

### `SetRechargeDelay` / `GetRechargeDelay`

```cpp
void SetRechargeDelay(const FFloatRange& InRechargeDelay);
FFloatRange GetRechargeDelay() const;
```
* **Specifiers:** Both are `UFUNCTION(BlueprintCallable, Category="Limen|Attributes")`.
* **Behavior:** Store and return the delay range. After a non-recharge value update, a random delay is scheduled if the range has a lower bound; an absent upper bound is treated as the largest float.

### `SetValue`

```cpp
void SetValue(const float Value);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Attributes")`
* **Parameters:** Desired absolute value.
* **Behavior:** Clamps values above maximum to maximum, below `MinValue` to minimum, and otherwise assigns through `SetCurrentValueAs`; frozen attributes ignore the resulting change.

### `SetMaxValue`

```cpp
void SetMaxValue(const float NewMaxValue);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Attributes")`
* **Behavior:** Sets the maximum to at least `MinValue`, marks it dirty for replication, then calls `SetValue(CurrentValue)` so the current value is clamped to the updated bounds when it is not frozen.

### `ModifyValueBy`

```cpp
void ModifyValueBy(const float Value);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Attributes")`
* **Parameters:** Signed amount; negative values reduce current value.
* **Behavior:** Adds the amount and clamps at maximum/minimum using `SetCurrentValueAsMax/Min`; an in-range result is assigned directly.

### `SafeModifyValueBy`

```cpp
float SafeModifyValueBy(const float Value);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Attributes")`
* **Returns:** The absolute amount of the requested change that was not applied after normal bounded modification. Frozen or already-at-bound cases are reflected in this difference too.

### `ModifyValuePercentageBy`

```cpp
void ModifyValuePercentageBy(const float Percent);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Attributes")`
* **Parameters:** Fractional multiplier; e.g. `0.1f` adds ten percent of the current value, and a negative fraction removes a portion.
* **Behavior:** Computes `CurrentValue + CurrentValue * Percent` and clamps at bounds.

### `ModifyMaxValueBy`

```cpp
void ModifyMaxValueBy(const float Value);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Attributes")`
* **Behavior:** Adds `Value` to the maximum but not below `MinValue`, then calls `SetValue(CurrentValue)` to clamp current value to the new bounds.

### `ModifyMaxValuePercentageBy`

```cpp
void ModifyMaxValuePercentageBy(const float Percent);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Attributes")`
* **Behavior:** Calls `ModifyMaxValueBy(MaxValue * Percent)`; `Percent` is a fraction, not a 0–100 number.

### `Empty` / `Full`

```cpp
void Empty();
void Full();
```
* **Specifiers:** Both are `UFUNCTION(BlueprintCallable, Category="Limen|Attributes")`.
* **Behavior:** Set current value to minimum or maximum through the bound-aware helpers. No notification occurs when already at the bound or frozen.

### `GetMaxValue` / `GetMinValue` / `GetCurrentValue`

```cpp
float GetMaxValue() const;
float GetMinValue() const;
float GetCurrentValue() const;
```
* **Specifiers:** Each is `UFUNCTION(BlueprintCallable, Category="Limen|Attributes")`.
* **Returns:** Current maximum, fixed minimum (`0.f`), and current value respectively.

### `GetCurrentValueAsPercentage` / `GetCurrentValueNormalized`

```cpp
float GetCurrentValueAsPercentage() const;
float GetCurrentValueNormalized() const;
```
* **Specifiers:** Each is `UFUNCTION(BlueprintCallable, Category="Limen|Attributes")`.
* **Returns:** `CurrentValue * 100 / MaxValue` and `CurrentValue / MaxValue`, respectively; both return `0.f` when `MaxValue` is nearly zero.

### `IsEmpty` / `IsFull`

```cpp
bool IsEmpty() const;
bool IsFull() const;
```
* **Specifiers:** Each is `UFUNCTION(BlueprintCallable)`.
* **Returns:** Whether current value is nearly equal to the minimum or maximum, respectively.

### `GetValueUntilMax`

```cpp
float GetValueUntilMax() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`
* **Returns:** `MaxValue - CurrentValue`, without additional clamping.

### `StatsMakeSense`

```cpp
bool StatsMakeSense() const;
```
* **Specifiers:** `C++ only`
* **Returns:** True only when maximum is greater than minimum and current value lies inclusively within the bounds.

### `SetCurrentValueAsMax` / `SetCurrentValueAsMin`

```cpp
void SetCurrentValueAsMax();
void SetCurrentValueAsMin();
```
* **Specifiers:** `C++ only`
* **Behavior:** Return without action if frozen or already at the corresponding bound. Otherwise assign the bound, mark current value dirty, call `AttributeFull`/`AttributeEmpty`, and broadcast the matching bound delegate. These direct bound paths do not call `AttributeUpdated` or broadcast `OnAttributeChanged` on the authority.

### `SetCurrentValueAs`

```cpp
void SetCurrentValueAs(const float Value);
```
* **Specifiers:** `C++ only`
* **Behavior:** Assigns without bounds clamping; returns if frozen or nearly equal to the existing value. On change, it may freeze when `FreezeRange` contains the new value, then calls `AttributeUpdated` and broadcasts `OnAttributeChanged`.

### `GetOwnerAbilityComponent` / `GetOwner`

```cpp
ULimenAbilityComponent* GetOwnerAbilityComponent() const;
AActor* GetOwner() const;
```
* **Specifiers:** `C++ only`
* **Returns:** The corresponding weakly held reference, or `nullptr` if it is invalid.

### `GetOwner<T>`

```cpp
template<typename T>
T* GetOwner() const;
```
* **Specifiers:** `C++ only`
* **Behavior:** Casts the owner to `T`; returns `nullptr` when it is not that actor type.

### `FreezeAttribute` / `IsFrozen`

```cpp
void FreezeAttribute(const bool bShouldFreeze);
bool IsFrozen() const;
```
* **Specifiers:** `C++ only`
* **Behavior:** Set and query the freeze flag. Normal current-value setters and bound helpers do not change a frozen attribute; freezing does not stop tick by itself.

### `operator+=` / `operator-=`

```cpp
ULimenAttributeBase& operator+=(const float Value);
ULimenAttributeBase& operator-=(const float Value);
```
* **Specifiers:** `C++ only`
* **Behavior:** Apply bounded `ModifyValueBy` with the supplied amount or its negation and return `*this`.

### `IsBeingUpdatedByRecharge`

```cpp
bool IsBeingUpdatedByRecharge() const;
```
* **Specifiers:** `C++ only`, protected
* **Returns:** Whether the current update is inside the recharge tick bracket.

### `Recharge`

```cpp
virtual void Recharge(float DeltaTime);
```
* **Specifiers:** `C++ only`, protected
* **Behavior:** Adds `RechargeRate * DeltaTime` through `ModifyValueBy`; derived classes may override the per-tick recharge operation.

### `AttributeEmpty` / `AttributeFull` / `AttributeUpdated`

```cpp
virtual void AttributeEmpty();
virtual void AttributeFull();
virtual void AttributeUpdated();
```
* **Specifiers:** `C++ only`, protected
* **Behavior:** Empty hooks for reaching minimum, reaching maximum, and changing current value. The base `AttributeUpdated` schedules a random recharge delay after non-recharge changes when `RechargeDelay` has a lower bound.

### `OnRep_CurrentValue`

```cpp
virtual void OnRep_CurrentValue();
```
* **Specifiers:** `UFUNCTION()`, protected
* **Behavior:** When the replicated current value is at/below minimum, calls `AttributeEmpty` and broadcasts `OnAttributeEmpty`; otherwise, when it is at/above maximum, calls `AttributeFull` and broadcasts `OnAttributeFull`. It then calls `AttributeUpdated` and broadcasts `OnAttributeChanged` for every replication notification.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `OnAttributeEmpty` | `FAttributeUpdate(ULimenAttributeBase* Attribute, const float NewValue)` | After a local bound helper changes value to minimum, or in `OnRep_CurrentValue` when replicated value is at/below minimum. |
 `OnAttributeFull` | `FAttributeUpdate(ULimenAttributeBase* Attribute, const float NewValue)` | After a local bound helper changes value to maximum, or in `OnRep_CurrentValue` when replicated value is at/above maximum. |
 `OnAttributeChanged` | `FAttributeUpdate(ULimenAttributeBase* Attribute, const float NewValue)` | After an actual change through `SetCurrentValueAs` (including ordinary in-range `SetValue`/modify paths); also after every `OnRep_CurrentValue` call. The authority-side bound helpers do not broadcast it. |

These are native multicast delegates, not `UPROPERTY` Blueprint-assignable events. An authority-side in-range update calls `AttributeUpdated` and broadcasts `OnAttributeChanged`; reaching a bound through `SetCurrentValueAsMax/Min` calls the matching hook and delegate only, without starting a recharge delay. On replication, the bound-specific event (when applicable) fires before `AttributeUpdated` and `OnAttributeChanged`.

## Lifecycle & Usage Notes

Use the actor overload to associate the attribute with its owner/component; it invokes the no-argument initializer to apply `InitialValue`, clear deactivation freezing, and enable conditional ticking. The no-argument overload is also available for standalone initialization but does not bind owner context. Initialization does not clear explicit freezing, so an attribute frozen with `FreezeAttribute(true)` remains frozen if the same instance is initialized again. Deinitialization clears its recharge timer and weak owner references and disables ticking. Tick runs only for initialized, non-class-default authoritative instances, ignores pause/editor worlds, and asserts authority inside `Tick`.

Normal mutation helpers clamp to the current bounds, but `SetCurrentValueAs` and initialization do not clamp. `SetMaxValue` enforces a minimum of `MinValue` and reclamps current value through `SetValue`; normalized and percentage getters return zero when the maximum is nearly zero. A configured freeze range is checked by `SetCurrentValueAs` after a changed in-range assignment; bound-setting helpers do not perform that freeze-range check. Explicit freezing is separate from the deactivation freeze and must be cleared with `FreezeAttribute(false)`. Value mutation methods do not check `HasAuthority()` themselves, so callers must route gameplay changes through the authoritative instance.

<!-- BUG: Authority-side SetCurrentValueAsMax/SetCurrentValueAsMin skip AttributeUpdated and OnAttributeChanged, so bound transitions do not start RechargeDelay or emit the generic changed delegate. -->
<!-- BUG: SetCurrentValueAs and Initialize() assign without bounds clamping; callers can configure InitialValue outside MinValue..MaxValue. -->

## Related
* [Attributes System](limen-ability-system-system-attributes.md)
* [Quick Start: Attributes](limen-ability-system-quickstart-attributes.md)
* [ULimenHealthAttribute](limen-ability-system-api-ulimen-health-attribute.md)
* [ULimenStaminaAttribute](limen-ability-system-api-ulimen-stamina-attribute.md)