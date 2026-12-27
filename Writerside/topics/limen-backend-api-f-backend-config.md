# FBackendConfig

 | |
 :--- | :--- |
 **Module** | `LimenBackend` |
 **Header** | `#include "Developer/LimenBackendDeveloperSettings.h"` |
 **Inherits** | Plain C++ struct |
 **Reflection** | `USTRUCT()` |

## Purpose & Role

`FBackendConfig` is the runtime value object used to describe one backend connection. It groups the target address and transport options with the request headers, timeout, pending-request limit, and optional request-payload encryption key. The subsystem copies one of these values from each configured `FBackendDefinition` into its selected interface implementation.

Use this struct when defining a backend in `ULimenBackendDeveloperSettings` or when initializing an `ILimenBackendInterface` directly. It does not own HTTP requests or perform validation; `GetURL()` only formats the configured scheme, host, and port.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `EncryptionKey` | `FString` | Empty string | `EditAnywhere` | Key passed to the JSON bridge's request-body encryption helper. An empty key leaves serialized JSON unencrypted. |
 `TargetAddress` | `FString` | `"127.0.0.1"` | `EditAnywhere` | Backend host name or IP address used by `GetURL()`. |
 `TargetPort` | `int32` | `80` | `EditAnywhere` | Port appended to the base URL unless it is the standard port for the selected scheme (`80` for HTTP or `443` for HTTPS). |
 `bUseSecureConnection` | `bool` | `false` | `EditAnywhere` | Chooses `http` or `https` when the base URL is built. |
 `GlobalHeaders` | `TMap<FString, FString>` | `Content-Type: application/json` and `Accept: application/json` | `EditAnywhere` | Default headers copied onto each request by `ULimenJsonBackendBridge`. The constructor seeds these entries. |
 `DefaultRequestTimeout` | `float` | `5.f` seconds | `EditAnywhere` | Timeout used when a request's custom timeout is zero or negative. |
 `MaxPendingRequestsAllowed` | `int32` | `10` | `EditAnywhere` | Maximum number of requests that the JSON bridge will track at once; a request is rejected when the current count is already at this limit. |

## Functions

### `FBackendConfig`

```cpp
FBackendConfig();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** A default configuration value.
* **Behavior:** Initializes `GlobalHeaders` with JSON `Content-Type` and `Accept` headers. The other member initializers provide the defaults shown above.

### `GetURL`

```cpp
FORCEINLINE FString GetURL() const;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** The scheme and host, with a port suffix when the configured port is not standard for that scheme.
* **Behavior:** Returns `http://<address>` or `https://<address>`. It omits `:80` for HTTP and `:443` for HTTPS; every other configured port is appended as `:<port>`. It does not normalize or validate the host.

## Lifecycle & Usage Notes

The settings-backed subsystem passes a configuration by const reference to `InitializeBackend`; the JSON bridge stores a copy as its active configuration. A custom timeout passed to `SendRequest` overrides `DefaultRequestTimeout` only when it is positive.

```cpp
FBackendConfig Config;
Config.TargetAddress = TEXT("api.example.com");
Config.bUseSecureConnection = true;
Config.TargetPort = 443;
const FString BaseUrl = Config.GetURL(); // https://api.example.com
```

## Related
* [Backend Bridge](limen-backend-system-backend-bridge.md)
* [Quick Start](limen-backend-quickstart-backend-bridge.md)
* [`FBackendDefinition`](limen-backend-api-f-backend-definition.md)
* [`ILimenBackendInterface`](limen-backend-api-ilimen-backend-interface.md)