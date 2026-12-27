# FBackendDefinition

 | |
 :--- | :--- |
 **Module** | `LimenBackend` |
 **Header** | `#include "Developer/LimenBackendDeveloperSettings.h"` |
 **Inherits** | Plain C++ struct |
 **Reflection** | `USTRUCT()` |

## Purpose & Role

`FBackendDefinition` is one entry in the project-level backend list. It connects a lookup name to a UObject class that implements `ILimenBackendInterface`, and supplies the `FBackendConfig` that the subsystem applies to the created instance. It is configuration data only: creation and ownership are handled by `ULimenBackendBridgeSubsystem`.

The subsystem iterates the configured entries in order during initialization, constructs each class as a child of the subsystem, initializes the interface with the entry's config, and stores the result under `Id`. IDs are the lookup keys used by `GetInterface`.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `Id` | `FName` | `NAME_None` (default-constructed `FName`) | `EditAnywhere` | Identifier used as the key in the subsystem's backend map. `GetInterface` returns null for an identifier that is not present. |
 `Class` | `TSubclassOf<UObject>` | Unset class | `EditAnywhere`, `meta=(MustImplement="/Script/LimenBackend.LimenBackendInterface")` | UObject class instantiated for this definition. The editor metadata requires the reflected interface; subsystem initialization also uses `check` assertions to verify the created object and interface. |
 `Config` | `FBackendConfig` | Default-constructed configuration | `EditAnywhere` | Configuration passed to the newly created interface's `InitializeBackend` method. Its default headers and other values are documented on [`FBackendConfig`](limen-backend-api-f-backend-config.md). |

## Lifecycle & Usage Notes

`ULimenBackendDeveloperSettings::BackendInterfaces` contains these definitions. `ULimenBackendBridgeSubsystem::ShouldCreateSubsystem` requires both the subsystem setting to be enabled and this array to be non-empty. A definition with an invalid class or an object that does not implement the interface fails the subsystem's `check` assertions during initialization; the class metadata is not a substitute for providing a valid implementation.

## Related
* [Backend Bridge](limen-backend-system-backend-bridge.md)
* [Quick Start](limen-backend-quickstart-backend-bridge.md)
* [`FBackendConfig`](limen-backend-api-f-backend-config.md)
* [`ULimenBackendDeveloperSettings`](limen-backend-api-ulimen-backend-developer-settings.md)
* [`ULimenBackendBridgeSubsystem`](limen-backend-api-ulimen-backend-bridge-subsystem.md)