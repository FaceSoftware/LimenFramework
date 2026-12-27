# ILimenBackendInterface

 | |
 :--- | :--- |
 **Module** | `LimenBackend` |
 **Header** | `#include "Interfaces/LimenBackendInterface.h"` |
 **Inherits** | No C++ base class; paired with [`ULimenBackendInterface`](limen-backend-api-ulimen-backend-interface.md) for Unreal reflection |
 **Reflection** | Plain C++ interface generated with `GENERATED_BODY()` |

## Purpose & Role

`ILimenBackendInterface` is the C++ contract used by code that configures a backend or sends requests. It keeps callers independent of the concrete transport class: the game-instance subsystem stores implementations through this interface, and `ULimenJsonBackendBridge` is the supplied HTTP/JSON implementation. A custom backend can implement the same contract while providing different transport behavior.

The interface is an abstract contract, not a UObject that can be instantiated by itself. To use it through Unreal's reflected class settings and `TScriptInterface`, a concrete UObject implementation must also derive from the paired `UInterface` type and implement every pure virtual function.

## Request Types

`EHttpVerb` is a nested `uint8` enum identifying the supported methods: `GET` (`0x0`), `POST` (`0x1`), `PUT` (`0x2`), and `DEL` (`0x4`). The JSON bridge maps `DEL` to the HTTP method string `DELETE`. Any other enum value reaches `checkNoEntry()` in that bridge.

## Functions

All methods below are pure virtual C++ functions. They have no `UFUNCTION` specifiers; concrete implementations define their actual validation and side effects.

### `InitializeBackend`

```cpp
virtual void InitializeBackend(const FBackendConfig& Config) = 0;
```
* **Specifiers:** C++ only
* **Parameters:** `Config` — backend endpoint, headers, timeout, concurrency limit, and optional encryption key.
* **Returns:** Nothing.
* **Behavior:** Contract for replacing/applying the implementation's backend configuration. The supplied JSON bridge copies the value as its current config.

### `SetEncryptionKey`

```cpp
virtual void SetEncryptionKey(const FString& InKey) = 0;
```
* **Specifiers:** C++ only
* **Parameters:** `InKey` — key used by the implementation for request payloads.
* **Returns:** Nothing.
* **Behavior:** Contract for setting the encryption key. The JSON bridge stores the key directly in its active config.

### `SetTargetAddress`

```cpp
virtual void SetTargetAddress(const FString& InIPOrDomain) = 0;
```
* **Specifiers:** C++ only
* **Parameters:** `InIPOrDomain` — host name or IP address.
* **Returns:** Nothing.
* **Behavior:** Contract for changing the backend host. The JSON bridge stores the string without validation.

### `SetTargetPort`

```cpp
virtual void SetTargetPort(int32 InPort) = 0;
```
* **Specifiers:** C++ only
* **Parameters:** `InPort` — backend port number.
* **Returns:** Nothing.
* **Behavior:** Contract for changing the configured port. The JSON bridge stores the value without range validation.

### `SetUseSecureConnection`

```cpp
virtual void SetUseSecureConnection(bool bUseSSL) = 0;
```
* **Specifiers:** C++ only
* **Parameters:** `bUseSSL` — true selects HTTPS; false selects HTTP.
* **Returns:** Nothing.
* **Behavior:** Contract for switching the request scheme. The JSON bridge stores this flag, which `FBackendConfig::GetURL()` uses when building the base URL.

### `SetGlobalHeader`

```cpp
virtual void SetGlobalHeader(const FString& HeaderName, const FString& HeaderValue) = 0;
```
* **Specifiers:** C++ only
* **Parameters:** `HeaderName` — header key; `HeaderValue` — header value. In the supplied JSON bridge an empty value removes the named header.
* **Returns:** Nothing.
* **Behavior:** Contract for adding or replacing a default request header, or removing it according to the implementation's empty-value convention.

### `ClearGlobalHeaders`

```cpp
virtual void ClearGlobalHeaders() = 0;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Contract for removing all default headers. The JSON bridge empties its configured header map.

### `SetRequestTimeout`

```cpp
virtual void SetRequestTimeout(float InTimeout) = 0;
```
* **Specifiers:** C++ only
* **Parameters:** `InTimeout` — timeout in seconds.
* **Returns:** Nothing.
* **Behavior:** Contract for setting the default timeout. In the JSON bridge, this value is used when the per-request timeout is not positive.

### `GetEncryptionKey`

```cpp
virtual FString GetEncryptionKey() const = 0;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** The implementation's configured key.
* **Behavior:** Reads the active encryption key; the JSON bridge returns its stored config value.

### `GetTargetAddress`

```cpp
virtual FString GetTargetAddress() const = 0;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** The configured host name or IP address.
* **Behavior:** Reads the active target address; the JSON bridge returns its stored config value.

### `GetTargetPort`

```cpp
virtual int32 GetTargetPort() const = 0;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** The configured port number.
* **Behavior:** Reads the active target port; the JSON bridge returns its stored config value.

### `IsUsingSecureConnection`

```cpp
virtual bool IsUsingSecureConnection() const = 0;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** True when the implementation is configured to use HTTPS.
* **Behavior:** Reads the active secure-connection flag; the JSON bridge returns its stored config value.

### `GetGlobalHeader`

```cpp
virtual bool GetGlobalHeader(const FString& HeaderName, FString& OutHeaderValue) const = 0;
```
* **Specifiers:** C++ only
* **Parameters:** `HeaderName` — key to look up; `OutHeaderValue` — receives the value, or is reset when the key is not configured.
* **Returns:** True when the implementation has a value for `HeaderName`; otherwise false.
* **Behavior:** Contract for retrieving a configured default header. `ULimenJsonBackendBridge` searches its header map, copies the value and returns true on a match, and resets the output value and returns false when absent.

### `GetRequestTimeout`

```cpp
virtual float GetRequestTimeout() const = 0;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** The implementation's configured default request timeout, in seconds.
* **Behavior:** Contract for reading the default timeout. `ULimenJsonBackendBridge` returns `CurrentConfig.DefaultRequestTimeout`.

### `SendRequest`

```cpp
virtual bool SendRequest(EHttpVerb Verb, const FString& Endpoint, TSharedPtr<FJsonObject> Payload, const FOnBackendResponse& Callback, float CustomTimeout = 0.f) = 0;
```
* **Specifiers:** C++ only
* **Parameters:** `Verb` — requested method; `Endpoint` — path appended to the configured base URL; `Payload` — optional JSON object body; `Callback` — response delegate; `CustomTimeout` — positive seconds override, otherwise the implementation's default timeout.
* **Returns:** True when the implementation accepts/starts processing the request; false when it cannot process it. The exact acceptance conditions are implementation-specific.
* **Behavior:** Contract for sending an asynchronous backend request and forwarding the eventual response through `Callback`. The supplied JSON bridge applies its in-flight request cap, serializes a valid payload, and calls the callback on completion if bound.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `FOnBackendResponse` | `(int32 ResponseCode, const FString& ResponseRawPayload)` | Invoked by an implementation when it completes a request and the caller's delegate is bound. The supplied bridge uses the HTTP response code and unparsed response body; a transport failure supplies code `0` and a JSON error string. Rejected requests do not invoke it. |

## Lifecycle & Usage Notes

The subsystem obtains implementations from configured `FBackendDefinition` entries and calls `InitializeBackend` before exposing them through `GetInterface`. Bind the response delegate before calling `SendRequest` if a response is required. The callback payload is raw text, not a parsed `FJsonObject`.

## Related
* [Backend Bridge](limen-backend-system-backend-bridge.md)
* [Quick Start](limen-backend-quickstart-backend-bridge.md)
* [`ULimenBackendInterface`](limen-backend-api-ulimen-backend-interface.md)
* [`ULimenJsonBackendBridge`](limen-backend-api-ulimen-json-backend-bridge.md)