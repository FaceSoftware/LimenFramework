# ULimenJsonBackendBridge

 | |
 :--- | :--- |
 **Module** | `LimenBackend` |
 **Header** | `#include "BackendBridges/LimenJsonBackendBridge.h"` |
 **Inherits** | `UObject`, `ILimenBackendInterface` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenJsonBackendBridge` is the supplied UObject implementation of `ILimenBackendInterface`. It sends asynchronous HTTP requests to a configured HTTP/HTTPS endpoint, adds configured global headers, serializes valid `FJsonObject` payloads to JSON, optionally encrypts those request bodies, and forwards the response code and raw response text through the caller's delegate.

It owns a copy of the active `FBackendConfig` and tracks in-flight HTTP request pointers. Callers normally receive an initialized instance from `ULimenBackendBridgeSubsystem`; they need not instantiate the class unless directly managing an implementation.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `CurrentConfig` | `FBackendConfig` | Default-constructed config | Private C++ member | Configuration used to build URLs, apply headers and timeouts, enforce the pending cap, and encrypt valid payloads. Replaced by `InitializeBackend` or changed through the setters. |
 `PendingRequests` | `TSet<FHttpRequestPtr>` | Empty set | Private C++ member | Requests accepted for processing and not yet removed by completion or immediate processing failure. It also provides the current count checked against `MaxPendingRequestsAllowed`. |

## Functions

### `ULimenJsonBackendBridge`

```cpp
ULimenJsonBackendBridge();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** A bridge UObject.
* **Behavior:** The constructor body is empty; member default construction provides the initial `CurrentConfig` and empty pending set.

### `BeginDestroy`

```cpp
virtual void BeginDestroy() override;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Moves the pending request set to a local set, resets the member set, unbinds each request's completion delegate, cancels each request, and then calls `Super::BeginDestroy()`. A cancelled in-flight request does not forward the client callback through this path.

### `InitializeBackend`

```cpp
virtual void InitializeBackend(const FBackendConfig& Config) override;
```
* **Specifiers:** C++ only
* **Parameters:** `Config` — full endpoint, headers, timeout, request cap, and encryption configuration.
* **Returns:** Nothing.
* **Behavior:** Copies `Config` into `CurrentConfig` and logs the resulting base URL.

### `SetEncryptionKey`

```cpp
virtual void SetEncryptionKey(const FString& InKey) override;
```
* **Specifiers:** C++ only
* **Parameters:** `InKey` — key passed to the internal payload encryption helper.
* **Returns:** Nothing.
* **Behavior:** Assigns the value to `CurrentConfig.EncryptionKey`; no validation occurs in the setter.

### `SetTargetAddress`

```cpp
virtual void SetTargetAddress(const FString& InIPOrDomain) override;
```
* **Specifiers:** C++ only
* **Parameters:** `InIPOrDomain` — host name or IP address.
* **Returns:** Nothing.
* **Behavior:** Assigns the host string to `CurrentConfig.TargetAddress` without validation.

### `SetTargetPort`

```cpp
virtual void SetTargetPort(int32 InPort) override;
```
* **Specifiers:** C++ only
* **Parameters:** `InPort` — configured port.
* **Returns:** Nothing.
* **Behavior:** Assigns the port to `CurrentConfig.TargetPort` without range validation.

### `SetUseSecureConnection`

```cpp
virtual void SetUseSecureConnection(bool bUseSSL) override;
```
* **Specifiers:** C++ only
* **Parameters:** `bUseSSL` — whether the generated URL uses HTTPS.
* **Returns:** Nothing.
* **Behavior:** Assigns the flag to `CurrentConfig.bUseSecureConnection`.

### `SetGlobalHeader`

```cpp
virtual void SetGlobalHeader(const FString& HeaderName, const FString& HeaderValue) override;
```
* **Specifiers:** C++ only
* **Parameters:** `HeaderName` — header key; `HeaderValue` — value, where an empty string removes the key.
* **Returns:** Nothing.
* **Behavior:** Removes `HeaderName` from the map for an empty value; otherwise calls `TMap::Add`, which adds the key or replaces its existing value.

### `SetRequestTimeout`

```cpp
virtual void SetRequestTimeout(float InTimeout) override;
```
* **Specifiers:** C++ only
* **Parameters:** `InTimeout` — new default timeout in seconds.
* **Returns:** Nothing.
* **Behavior:** Assigns the value to `CurrentConfig.DefaultRequestTimeout`. `SendRequest` uses this value whenever `CustomTimeout` is not positive.

### `ClearGlobalHeaders`

```cpp
virtual void ClearGlobalHeaders() override;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Empties `CurrentConfig.GlobalHeaders`. This also removes the JSON defaults seeded by `FBackendConfig` until they are added again.

### `GetEncryptionKey`

```cpp
virtual FString GetEncryptionKey() const override;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** `CurrentConfig.EncryptionKey`.
* **Behavior:** Returns the currently stored key by value.

### `GetTargetAddress`

```cpp
virtual FString GetTargetAddress() const override;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** `CurrentConfig.TargetAddress`.
* **Behavior:** Returns the currently stored address by value.

### `GetTargetPort`

```cpp
virtual int32 GetTargetPort() const override;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** `CurrentConfig.TargetPort`.
* **Behavior:** Returns the currently stored port.

### `IsUsingSecureConnection`

```cpp
virtual bool IsUsingSecureConnection() const override;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** `CurrentConfig.bUseSecureConnection`.
* **Behavior:** Returns whether the current configuration selects HTTPS.

### `GetGlobalHeader`

```cpp
virtual bool GetGlobalHeader(const FString& HeaderName, FString& OutHeaderValue) const override;
```
* **Specifiers:** C++ only
* **Parameters:** `HeaderName` — key to look up; `OutHeaderValue` — receives the configured value, or is reset if the key is absent.
* **Returns:** True if the header exists; otherwise false.
* **Behavior:** Looks up `HeaderName` in `CurrentConfig.GlobalHeaders`. On a match, copies the value into `OutHeaderValue` and returns true; on a miss, clears `OutHeaderValue` and returns false.

### `GetRequestTimeout`

```cpp
virtual float GetRequestTimeout() const override;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** `CurrentConfig.DefaultRequestTimeout`, in seconds.
* **Behavior:** Returns the configured default request timeout.

### `SendRequest`

```cpp
virtual bool SendRequest(EHttpVerb Verb, const FString& Endpoint, TSharedPtr<FJsonObject> Payload, const FOnBackendResponse& Callback, float CustomTimeout = 0.f) override;
```
* **Specifiers:** C++ only
* **Parameters:** `Verb` — `GET`, `POST`, `PUT`, or `DEL`; `Endpoint` — appended directly to the configured base URL; `Payload` — optional JSON body; `Callback` — response handler; `CustomTimeout` — positive per-request timeout, otherwise the configured default.
* **Returns:** False if the UObject is being destroyed, the number of pending requests is at its configured maximum, or `ProcessRequest()` fails. True once Unreal's HTTP request processing starts.
* **Behavior:** Creates an HTTP request, translates the enum to `GET`, `POST`, `PUT`, or `DELETE`, concatenates `CurrentConfig.GetURL()` with `Endpoint`, chooses the positive custom timeout or configured default, and applies every global header. For a valid payload it serializes JSON and sets the content to the result of `Encrypt`; if the payload is null or serialization fails, it does not set a body, but still proceeds with the request. It binds the completion handler and adds the request to `PendingRequests` before starting it. If processing fails, it removes and unbinds the request and returns false; otherwise it logs the endpoint and returns true. The endpoint is concatenated without path normalization.

### `Encrypt` (private)

```cpp
static FString Encrypt(const FString& InString, const FString& InKey);
```
* **Specifiers:** C++ only; private static helper
* **Parameters:** `InString` — serialized JSON text; `InKey` — configured encryption key.
* **Returns:** Empty text for an empty input or failed wrapper serialization; the original input when the key is empty; otherwise a JSON object containing a Base64 `ciphertext` string.
* **Behavior:** Zeroes a 33-byte ANSI buffer, copies up to 33 bytes from the converted key string, then uses the first 32 bytes as the AES key. It converts the input to UTF-8, pads its byte array with zeroes to a 16-byte boundary, encrypts it with `FAES::EncryptData`, Base64-encodes the result, and serializes it as `{"ciphertext":"..."}`. The wrapper contains no authentication data, and this module provides no corresponding decrypt operation.

### `OnHttpResponseReceived` (private)

```cpp
void OnHttpResponseReceived(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bWasSuccessful, FOnBackendResponse ClientCallback);
```
* **Specifiers:** C++ only; private completion handler
* **Parameters:** `Request` — completed request; `Response` — HTTP response, possibly invalid; `bWasSuccessful` — transport completion status; `ClientCallback` — callback supplied to `SendRequest`.
* **Returns:** Nothing.
* **Behavior:** Ignores invalid requests and requests no longer present in the pending set. For a tracked request, removes it and unbinds its completion delegate. On transport failure or invalid response, logs an error and executes the callback if bound with status `0` and `{"error": "Network failure"}`. Otherwise it logs receipt and forwards the response's HTTP status code and content string unchanged. It does not parse the response body as JSON.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `FOnBackendResponse` | `(int32 ResponseCode, const FString& ResponseRawPayload)` | `OnHttpResponseReceived` executes the supplied delegate after a tracked request completes, if bound. Successful transport forwards the response code and body; failed transport forwards code `0` and a network-failure JSON string. |

## Lifecycle & Usage Notes

The subsystem calls `InitializeBackend` before returning this object to consumers. Request callbacks run through Unreal HTTP completion handling; the implementation tracks pending requests to enforce its configured cap, and cancels/unbinds them during `BeginDestroy`. A positive custom timeout overrides the config; zero and negative values select the config default.

`FBackendConfig` defaults headers to JSON content/accept, HTTP to port 80, timeout to five seconds, and the pending cap to ten. The bridge's encryption is only applied to valid request payloads when the key is non-empty. Encryption zero-pads plaintext to the AES block size and does not add authentication; use HTTPS for transport security.

## Related
* [Backend Bridge](limen-backend-system-backend-bridge.md)
* [Quick Start](limen-backend-quickstart-backend-bridge.md)
* [`ILimenBackendInterface`](limen-backend-api-ilimen-backend-interface.md)
* [`ULimenBackendBridgeSubsystem`](limen-backend-api-ulimen-backend-bridge-subsystem.md)
* [`FBackendConfig`](limen-backend-api-f-backend-config.md)