# Backend Bridge

 | |
 :--- | :--- |
 **Module** | `LimenBackend` |
 **Entry Point** | `ULimenBackendBridgeSubsystem` (`UGameInstanceSubsystem`) |
 **Dependencies** | Public: `Core`, `HTTP`, `DeveloperSettings`. Private: `CoreUObject`, `Engine`, `Slate`, `SlateCore`, `Json`, `JsonUtilities`, `LimenCore`, `HTTPServer`, `Sockets` |

## Overview & Problem Solved

The Backend Bridge lets game code send JSON requests to a web service without building URLs, setting headers, tracking `IHttpRequest` objects, or cancelling them on teardown at every call site.

It provides:

* **Named backends.** Each backend is declared in settings as an ID, an implementation class, and a configuration. Gameplay code asks for an ID and receives an `ILimenBackendInterface`.
* **A replaceable implementation.** Callers depend on the interface. The implementation class is a settings value.
* **A default JSON/HTTP implementation.** `ULimenJsonBackendBridge` builds the URL, applies default headers and timeouts, optionally encrypts the request body, limits the number of in-flight requests, and reports each completion through a single delegate.

Use this system for request/response calls such as score submission, profile loading, or remote configuration. It does not provide persistent connections, a request queue, retries, response decryption, or response parsing. It does not use the Online Subsystem or Steam, although the containing `LimenOnline` plugin enables them.

<note>

The headers of `ULimenBackendBridgeSubsystem` and `ULimenJsonBackendBridge` mark both classes as work in progress that may be broken or partially implemented.

</note>

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ULimenBackendDeveloperSettings`](limen-backend-api-ulimen-backend-developer-settings.md) | Project settings (**Project Settings > Game > Limen Backend**, `Config=Limen`). Holds the on/off switch and the list of backend definitions. |
 [`FBackendDefinition`](limen-backend-api-f-backend-definition.md) | One entry: `Id`, implementation `Class`, and `Config`. |
 [`FBackendConfig`](limen-backend-api-f-backend-config.md) | Host, port, HTTPS flag, default headers, timeout, encryption key, and in-flight limit. Builds the base URL with `GetURL()`. |
 [`ULimenBackendBridgeSubsystem`](limen-backend-api-ulimen-backend-bridge-subsystem.md) | Creates one implementation object per definition, initializes it, keeps it alive, and resolves it by ID. |
 [`ULimenBackendInterface`](limen-backend-api-ulimen-backend-interface.md) | Unreal reflection type for the interface. Used by the `MustImplement` filter on `FBackendDefinition::Class`. |
 [`ILimenBackendInterface`](limen-backend-api-ilimen-backend-interface.md) | C++ contract for configuration and requests. Declares `EHttpVerb` and the `FOnBackendResponse` delegate. |
 [`ULimenJsonBackendBridge`](limen-backend-api-ulimen-json-backend-bridge.md) | Default HTTP implementation of the interface. |
 [`FLimenBackendModule`](limen-backend-api-flimen-backend-module.md) | Module entry point. `StartupModule()` and `ShutdownModule()` are empty. |

The layers are decoupled as follows:

* The subsystem only knows the interface. It never references `ULimenJsonBackendBridge`.
* The bridge does not know about the subsystem or the developer settings object. It receives an `FBackendConfig` by value and can be created on its own with `NewObject`.
* The whole API is C++ only. The module declares no `BlueprintCallable` functions, and no Gameplay Tags.

## Lifecycle & Data Flow

```text
Project settings (FBackendDefinition[])
        |  Initialize: NewObject + InitializeBackend(Config)
        v
ULimenBackendBridgeSubsystem  -- GetInterface(Id) -->  ILimenBackendInterface
                                                              |  SendRequest
                                                              v
                                                  FHttpModule request  -->  server
                                                              |
                                    FOnBackendResponse(Code, RawBody)  <--+
```

### Initialization

1. `ULimenBackendBridgeSubsystem::ShouldCreateSubsystem` returns `true` only if the base class allows creation, `bUseBackendSubsystem` is `true`, and `BackendInterfaces` is not empty. The switch is `false` by default, so the subsystem does not exist until you enable it.
2. `Initialize` iterates the definitions. For each one it:
    1. Creates a transient, uniquely named object of `Class`, outered to the subsystem.
    2. Wraps it in a `TStrongObjectPtr` and a `TScriptInterface<ILimenBackendInterface>`.
    3. Asserts with `check` that both are valid.
    4. Calls `InitializeBackend(Config)`.
    5. Stores the strong reference in `BackendInterfaceObjects` and the interface in the `BackendInterfaces` map under `Id`.

`ULimenJsonBackendBridge::InitializeBackend` copies the configuration into the bridge and logs the base URL. No network traffic happens at this stage, and the server is not checked for reachability. Later changes to project settings do not affect the copy.

Each definition gets its own instance, even when several definitions use the same class. Every instance keeps its own configuration, pending requests, and request limit.

The subsystem does not validate the definitions:

* A definition with no `Class`, or with a class that does not natively implement `ILimenBackendInterface`, is not skipped. It fails in object creation or in the `check` calls.
* Two definitions with the same `Id` both create and initialize an object, but the map keeps only the later one. The earlier object stays alive and cannot be retrieved.

### Runtime Execution

A request made through `ULimenJsonBackendBridge::SendRequest` follows this path:

1. **Admission.** It returns `false` if the bridge is being destroyed or if the number of pending requests is at or above `MaxPendingRequestsAllowed`. The callback is not invoked.
2. **Verb.** `GET`, `POST`, `PUT`, and `DEL` map to the wire verbs `GET`, `POST`, `PUT`, and `DELETE`.
3. **URL.** `CurrentConfig.GetURL() + Endpoint`, concatenated as is. No separator is added and nothing is URL-encoded.
4. **Timeout.** `CustomTimeout` if greater than zero, otherwise `DefaultRequestTimeout`. Both are in seconds.
5. **Headers.** Every entry of `GlobalHeaders` is applied.
6. **Body.** If `Payload` is valid, it is serialized to JSON and passed through the private `Encrypt` function. This happens for any verb, including `GET`. A null payload sends no body. If serialization fails, the request is still sent, without a body.
7. **Dispatch.** The request is added to `PendingRequests` and `ProcessRequest()` is called. If that returns `false`, the request is removed, its completion delegate is unbound, and `SendRequest` returns `false`.
8. **Completion.** `OnHttpResponseReceived` ignores requests that are no longer tracked. Otherwise it removes the request (freeing capacity before your callback runs), unbinds it (releasing the stored copy of your delegate), and calls your delegate once, if it is bound:
    * Transport failure or timeout: code `0` and the body `{"error": "Network failure"}`.
    * Any HTTP response, including 4xx and 5xx: the status code and the raw body.

<!-- TODO: verify whether the target engine version can invoke the completion delegate from inside a ProcessRequest() call that returns false; in that case the caller would receive both the callback and a false return value -->

The module does not change the HTTP delegate thread policy, so completion callbacks arrive on the game thread under the engine's default policy.

### Request Body Encryption

The bridge only transforms the **request body**. Headers, URL, and responses are not touched.

* If `EncryptionKey` is empty, the serialized JSON is sent as plain text.
* Otherwise:
    1. The key is converted to ANSI, and its first 32 characters are placed in a zero-filled 32-byte AES-256 key. Shorter keys are padded with zero bytes, longer keys are silently truncated, and there is no key derivation.
    2. The JSON is converted to UTF-8 and padded with zero bytes to a multiple of 16. No padding is added if the length is already a multiple of 16.
    3. The buffer is encrypted with `FAES::EncryptData`.
    4. The result is Base64-encoded and sent as a JSON object with one field, `ciphertext`.

The server must Base64-decode, decrypt with the same 32-byte key, and strip trailing zero bytes. Use ASCII characters in the key so that the client and server derive the same bytes.

<warning>

This is not a substitute for HTTPS. The bridge adds no initialization vector and no authentication tag, so the same payload and key always produce the same ciphertext, and the server cannot detect tampering from the body alone. A key stored in client configuration can also be extracted from a shipped build.

</warning>

### Teardown

1. `ULimenBackendBridgeSubsystem::Deinitialize` empties the `BackendInterfaces` map, then releases the strong references in `BackendInterfaceObjects`. From this point `GetInterface` returns `nullptr`. The objects are not destroyed immediately and their requests are not cancelled.
2. The bridge objects are destroyed by a later garbage collection pass.
3. `ULimenJsonBackendBridge::BeginDestroy` moves the pending set out, unbinds each completion delegate, and cancels each request. **Callers receive no callback for requests cancelled this way.**

A request can therefore still complete, and call your delegate, between `Deinitialize` and garbage collection. Bind callbacks in a way that is safe against destroyed objects (`BindUObject`, `BindWeakLambda`, or `BindSP`).

`GetInterface` returns a raw pointer that does not keep the backend alive. Do not cache it beyond the lifetime of the subsystem.

## Decoupling & Extension Points

### Provide your own implementation

Write a C++ `UObject` class that inherits `ILimenBackendInterface`, implement all of its pure virtual methods, and set it as the definition's `Class`. Typical reasons are a different wire format, request signing, response decryption, or an offline mock. The `MustImplement` metadata filters the class picker to implementers. The methods are plain C++ virtuals, so a Blueprint cannot implement them.

Your implementation is responsible for its own request tracking and cancellation.

<!-- TODO: verify that a class in another module can implement ILimenBackendInterface and link; ULimenBackendInterface is declared without MinimalAPI or LIMENBACKEND_API, and the module's only implementer is internal -->

### Subclass the JSON bridge

The interface methods on `ULimenJsonBackendBridge` are virtual overrides, so a subclass can override them. For example, override `SendRequest` to add a path prefix or a per-request header, then call `Super::SendRequest`. `Encrypt`, `CurrentConfig`, `PendingRequests`, and `OnHttpResponseReceived` are private, so a subclass cannot replace the encryption format or the response handling on its own.

### Change configuration at runtime

The interface setters change the live copy held by the bridge and affect later requests only. The matching getters read that copy back. `GetGlobalHeader` returns `false` and empties the output string when the header is not configured. Calling `InitializeBackend` again replaces the whole configuration, including headers added at runtime, and does not cancel pending requests.

A common use is adding a session token:

```cpp
Backend->SetGlobalHeader(TEXT("Authorization"), FString::Printf(TEXT("Bearer %s"), *SessionToken));
// An empty value removes the header.
Backend->SetGlobalHeader(TEXT("Authorization"), TEXT(""));
```

## Limitations & Edge Cases

* **No definition validation.** Missing classes and duplicate IDs are not reported as settings errors. See [Initialization](#initialization).
* **Default ID.** `GetInterface()` with no argument looks up `DefaultBackend` (`ULimenBackendBridgeSubsystem::DefaultBackendId`, a non-const static). A new definition has the ID `None`, so you must set it.
* **Fixed set of backends.** The subsystem builds its map once, in `Initialize`. There is no function to add, remove, or replace a backend afterwards.
* **`ClearGlobalHeaders` removes the defaults too**, including `Content-Type` and `Accept`.
* **No queue or retry.** A request over the limit is rejected. A limit of zero or less rejects every request.
* **No cancellation API.** Callers cannot cancel a single request.
* **Threading.** The pending set and configuration are not synchronized. Call the bridge from the game thread.
* **Networking.** Nothing is replicated. Each game instance (client, server, or PIE instance) owns separate bridges and sends its own requests.
* **URL building.** `TargetAddress` must be a bare host or IP address without a scheme or trailing slash. `Endpoint` should start with `/`.
* **Header dependencies.** Public headers use `CoreUObject` and `Engine` types, but the module lists those as private dependencies, so consumers must declare them. `LimenBackendInterface.h` uses `FJsonObject` without including or forward-declaring it, so include `Dom/JsonObject.h` before it instead of relying on PCH or transitive includes.

## Related

* [Quick Start: Backend Bridge](limen-backend-quickstart-backend-bridge.md)
* [Module Overview](limen-backend-overview.md)
