# ALimenGameplayManager

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "Actors/LimenGameplayManager.h"` |
| **Inherits** | `AInfo` |
| **Reflection** | `UCLASS(Abstract, Blueprintable)` |

## Purpose & Role

This abstract actor is a base for game-mode-scoped gameplay coordinators. It binds a weak game-mode reference, exposes a registration-tag-to-callback map for actors entering a gameplay system, and gates startup on the manager being the only instance of its class in a valid game world. Derive a Blueprint or C++ class to declare registrations and implement startup behavior. It is not a subsystem: it must exist as a world actor.

## Properties

The actor-registration map, bound GameMode weak pointer, and initialization flag are private implementation state; there are no public or protected data members.

## Functions

### `GetGameplayManager`
```cpp
static ALimenGameplayManager* GetGameplayManager(UObject* WorldContextObject, TSubclassOf<ALimenGameplayManager> ManagerClass);
template<typename ManagerClass> static ManagerClass* GetGameplayManager(UObject* WorldContextObject);
```
* **Specifiers:** First overload is `BlueprintCallable`; second is C++ template.
* **Parameters:** `WorldContextObject` resolves the world; `ManagerClass` selects the desired manager class in the first overload and must derive from `ALimenGameplayManager` in the template overload.
* **Returns:** The first matching manager or `nullptr` if none exists. The context-to-world lookup uses `Assert`; a missing/invalid context is not treated as an ordinary null result.
* **Behavior:** Iterates actors in the world and returns the first matching instance. This is a linear world scan; the header recommends a game-mode manager lookup for optimized access.

### `ALimenGameplayManager`
```cpp
explicit ALimenGameplayManager(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
```
* **Specifiers:** C++ constructor.
* **Parameters:** Unreal object initializer.
* **Returns:** None.
* **Behavior:** Enables ticking even while paused and initializes the internal initialized flag to false.

### `PostInitializeComponents`
```cpp
virtual void PostInitializeComponents() override;
```
* **Specifiers:** C++ override.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** After the base call, checks `CanStart()`. In a game world, failure logs an error and schedules actor destruction for the next tick. Success invokes `RegisterActors`, `Start`, then `BP_Start`, and only afterward marks the manager initialized.

### `BindGameMode`
```cpp
void BindGameMode(AGameModeBase* InGameMode);
```
* **Specifiers:** C++ only.
* **Parameters:** `InGameMode` — GameMode reference to retain weakly; null is accepted.
* **Returns:** None.
* **Behavior:** Replaces the stored weak GameMode pointer.

### `NotifyActorRegistry`
```cpp
virtual void NotifyActorRegistry(const FGameplayTag& Id, AActor* Actor);
```
* **Specifiers:** C++ virtual.
* **Parameters:** `Id` identifies the registered callback; `Actor` is passed to it.
* **Returns:** None.
* **Behavior:** Looks up the exact tag and invokes the callback if registered. Unknown tags are ignored; the function does not validate the actor pointer.

### `HasInitialized`
```cpp
bool HasInitialized() const;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** Whether successful startup and `BP_Start` have completed.
* **Behavior:** Reads the initialization flag.

### `GetGameMode`
```cpp
AGameModeBase* GetGameMode() const;
template<typename T> T* GetGameMode() const;
```
* **Specifiers:** Protected Blueprint-callable base overload and C++ typed template.
* **Parameters:** Template type `T` must derive from `AGameModeBase`.
* **Returns:** The bound weak GameMode if still valid; the typed overload returns a cast or `nullptr`.
* **Behavior:** Reads the weak reference without extending the GameMode lifetime.

### `RegisterActors`
```cpp
virtual void RegisterActors(TMap<FGameplayTag, TFunction<void(AActor*)>>& OutRegistrations);
```
* **Specifiers:** Protected C++ virtual extension point.
* **Parameters:** `OutRegistrations` receives registration tag/callback pairs.
* **Returns:** None.
* **Behavior:** Base implementation is empty. Override to populate registrations during manager startup.

### `AddOrReplaceRegistration`
```cpp
void AddOrReplaceRegistration(const FGameplayTag& Id, const TFunction<void(AActor*)>& RegistrationFunction);
template<typename T> void AddOrReplaceRegistration(const FGameplayTag& Id, const TFunction<void(T*)>& RegistrationFunction);
template<typename T> void AddOrReplaceRegistration(const FGameplayTag& Id, TWeakObjectPtr<T>* OutPtr);
template<typename RegisteredActorType, typename ObjectType>
void AddOrReplaceRegistration(const FGameplayTag& Id, ObjectType* Object,
    TMemFunPtrType<false, ObjectType, void(RegisteredActorType*)>::Type RegistrationFunction);
```
* **Specifiers:** Protected C++ overloads.
* **Parameters:** `Id` is the registry key; callback overloads accept an actor callback, a typed callback, an output weak pointer, or an object/member-function pair. Typed forms cast the supplied actor to the requested type; the weak-pointer form requires a non-null output pointer to assign.
* **Returns:** None.
* **Behavior:** The base overload inserts or replaces the tag callback. Wrapper overloads adapt actor pointers and invoke/assign their callback when `NotifyActorRegistry` receives that ID; they do not reject a failed cast before invoking a typed callback.

### `Start`
```cpp
virtual void Start();
```
* **Specifiers:** Protected C++ virtual extension point.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Base implementation is empty; called by `PostInitializeComponents` after registration setup.

### `CanStart`
```cpp
virtual bool CanStart() const;
```
* **Specifiers:** Protected C++ virtual extension point.
* **Parameters:** None.
* **Returns:** True only when exactly one actor of this class exists, its world is valid, and the world is a game world.
* **Behavior:** Searches the world for manager instances of the current class and verifies the world context.

### `BP_Start`
```cpp
UFUNCTION(BlueprintImplementableEvent, Category="Limen|Manager", meta=(DisplayName="On Manager Initialized"))
void BP_Start();
```
* **Specifiers:** `BlueprintImplementableEvent`.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Called after the C++ `Start()` hook on successful initialization; it is not called when `CanStart()` fails.

## Lifecycle & Usage Notes

Startup occurs in `PostInitializeComponents`, not `BeginPlay`. A duplicate manager of the same class in a game world is logged and destroyed on the next tick. `GetGameplayManagers` and `GetGameplayManager` scan actors, and callbacks are explicitly dispatched by `NotifyActorRegistry`; registration discovery itself is left to derived/game-mode code. The optional bound GameMode is weakly held.

## Related
* [Gameplay Framework](limen-core-system-gameplay-framework.md)
* [Quick Start](limen-core-quickstart-gameplay-framework.md)