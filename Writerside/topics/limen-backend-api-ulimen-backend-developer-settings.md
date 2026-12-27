# ULimenBackendDeveloperSettings

 | |
 :--- | :--- |
 **Module** | `LimenBackend` |
 **Header** | `#include "Developer/LimenBackendDeveloperSettings.h"` |
 **Inherits** | `UDeveloperSettings` |
 **Reflection** | `UCLASS(Config=Limen)` |

## Purpose & Role

`ULimenBackendDeveloperSettings` is the project configuration surface for opting into the backend subsystem and declaring backend implementations. The subsystem reads its default settings object during `ShouldCreateSubsystem` and `Initialize`; individual entries determine the classes to construct, their IDs, and the configurations passed to them.

The settings object does not itself construct backends or send requests. Configure it under the Game category and Limen Backend section, then use the subsystem to query the resulting implementations.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `bUseBackendSubsystem` | `bool` | `false` | `EditAnywhere, Config` | Enables creation of the backend game-instance subsystem. Even when true, the subsystem's `ShouldCreateSubsystem` also requires a non-empty `BackendInterfaces` array. |
 `BackendInterfaces` | `TArray<FBackendDefinition>` | Empty array | `EditAnywhere, Config` | Definitions used to create and initialize implementations. Each definition associates an ID and interface class with its `FBackendConfig`. |

## Functions

### `ULimenBackendDeveloperSettings`

```cpp
ULimenBackendDeveloperSettings();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** A settings object.
* **Behavior:** Sets `CategoryName` to `Game` and `SectionName` to `Limen Backend`. The settings class is declared with `Config=Limen`; both configurable properties are marked `Config`.

## Lifecycle & Usage Notes

The subsystem reads `GetDefault<ULimenBackendDeveloperSettings>()`; definitions are therefore treated as project defaults during subsystem creation and initialization. Set `bUseBackendSubsystem` to true and configure at least one valid `FBackendDefinition` for the subsystem to be created. Each configured class must implement the reflected backend interface and survive the subsystem's runtime `check` validation.

## Related
* [Backend Bridge](limen-backend-system-backend-bridge.md)
* [Quick Start](limen-backend-quickstart-backend-bridge.md)
* [`FBackendDefinition`](limen-backend-api-f-backend-definition.md)
* [`FBackendConfig`](limen-backend-api-f-backend-config.md)
* [`ULimenBackendBridgeSubsystem`](limen-backend-api-ulimen-backend-bridge-subsystem.md)