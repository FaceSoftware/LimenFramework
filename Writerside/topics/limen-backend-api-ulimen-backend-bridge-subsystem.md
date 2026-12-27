# ULimenBackendBridgeSubsystem

 | |
 :--- | :--- |
 **Module** | `LimenBackend` |
 **Header** | `#include "Subsystem/LimenBackendBridgeSubsystem.h"` |
 **Inherits** | `UGameInstanceSubsystem` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenBackendBridgeSubsystem` is the game-instance-scoped owner and lookup point for configured backend implementations. It turns the `ULimenBackendDeveloperSettings::BackendInterfaces` definitions into UObject instances, initializes each through `ILimenBackendInterface`, retains the objects, and returns interface pointers by `FName`.

Use it to retrieve a configured backend without constructing or depending on its concrete class. It is only created when the project setting enables it and at least one backend definition exists.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `DefaultBackendId` | `FName` | `"DefaultBackend"` | `inline static` | Default ID used by `GetInterface` when the caller omits its ID. It is a public static constant-like value, not a reflected property. |
 `BackendInterfaces` | `TMap<FName, TScriptInterface<ILimenBackendInterface>>` | Empty map | Private C++ member | Indexed interface map populated during `Initialize`. |
 `BackendInterfaceObjects` | `TArray<TStrongObjectPtr<UObject>>` | Empty array | Private C++ member | Strong references retaining created UObject implementations for the lifetime of the subsystem. |

## Functions

### `ShouldCreateSubsystem`

```cpp
virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
```
* **Specifiers:** C++ only
* **Parameters:** `Outer` — candidate owning object passed by the engine.
* **Returns:** True only if the base subsystem permits creation, `bUseBackendSubsystem` is true in developer settings, and at least one backend definition is configured.
* **Behavior:** First delegates to `Super::ShouldCreateSubsystem`; if that returns false, it short-circuits. Otherwise it reads the default `ULimenBackendDeveloperSettings` object and checks the enable flag and non-empty definitions array.

### `Initialize`

```cpp
virtual void Initialize(FSubsystemCollectionBase& Collection) override;
```
* **Specifiers:** C++ only
* **Parameters:** `Collection` — subsystem dependency collection supplied by Unreal.
* **Returns:** Nothing.
* **Behavior:** Calls the superclass, then iterates the configured backend definitions. For each one it calls `NewObject<UObject>` with this subsystem as the outer and the configured class, wraps the object in a strong pointer and `TScriptInterface`, asserts both are valid with `check`, calls `InitializeBackend(Config)`, then retains the object and adds the interface under its ID. A duplicate ID overwrites the map entry through `TMap::Add`; every created object is still added to the strong-reference array.

### `Deinitialize`

```cpp
virtual void Deinitialize() override;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Empties the interface lookup map and resets the strong-reference array, then calls `Super::Deinitialize()`. This removes the subsystem's lookup entries and explicit strong ownership of the created backend objects.

### `GetInterface`

```cpp
ILimenBackendInterface* GetInterface(const FName& Id = DefaultBackendId) const;
```
* **Specifiers:** C++ only
* **Parameters:** `Id` — configured backend identifier; defaults to `DefaultBackendId`.
* **Returns:** The stored interface pointer for the ID, or `nullptr` if the map has no matching key.
* **Behavior:** Searches the interface map and returns the mapped `TScriptInterface`'s interface pointer. It does not create an instance or fall back to another ID.

## Lifecycle & Usage Notes

The settings gate means `GetGameInstance()->GetSubsystem<ULimenBackendBridgeSubsystem>()` can return null when the feature is disabled or no backends are configured. A configured class must create a valid UObject implementing `ILimenBackendInterface`; initialization asserts this with `check`. Backend objects are constructed with the subsystem as outer and are explicitly held by `TStrongObjectPtr` until deinitialization.

## Related
* [Backend Bridge](limen-backend-system-backend-bridge.md)
* [Quick Start](limen-backend-quickstart-backend-bridge.md)
* [`FBackendDefinition`](limen-backend-api-f-backend-definition.md)
* [`ULimenBackendDeveloperSettings`](limen-backend-api-ulimen-backend-developer-settings.md)
* [`ILimenBackendInterface`](limen-backend-api-ilimen-backend-interface.md)