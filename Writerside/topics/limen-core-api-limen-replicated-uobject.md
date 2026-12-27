# ULimenReplicatedUObject

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "UObject/LimenReplicatedUObject.h"` |
| **Inherits** | `UObject` |
| **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenReplicatedUObject` adapts UObject network calls to an outer actor so a UObject can declare network RPCs and route them through the actor's net driver and connection context. It does not create its own network channel or replicate arbitrary UObject state; the outer actor must provide the network proxy context and the object must be created with that actor as an outer.

## Properties

`NetworkProxyActor` is a private mutable weak reference, lazily resolved from the UObject's outer actor. There are no public/protected properties.

## Functions

### `ULimenReplicatedUObject`
```cpp
ULimenReplicatedUObject();
```
* **Specifiers:** C++ constructor.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Empty constructor; no proxy is resolved until required.

### `IsSupportedForNetworking`
```cpp
virtual bool IsSupportedForNetworking() const override;
```
* **Specifiers:** `UObject` override.
* **Parameters:** None.
* **Returns:** Always true.
* **Behavior:** Unconditionally advertises network support.

### `GetFunctionCallspace`
```cpp
virtual int32 GetFunctionCallspace(UFunction* Function, FFrame* Stack) override;
```
* **Specifiers:** `UObject` override.
* **Parameters:** Function and stack passed by Unreal.
* **Returns:** `Local` for static/non-net functions or absent proxy; otherwise the proxy actor's callspace.
* **Behavior:** Checks function flags and delegates network callspace selection to the proxy actor when available. It assumes `Function` is non-null.

### `CallRemoteFunction`
```cpp
virtual bool CallRemoteFunction(UFunction* Function, void* Parameters,
    FOutParmRec* OutParms, FFrame* Stack) override;
```
* **Specifiers:** `UObject` override.
* **Parameters:** RPC function, parameter buffer, out-parameter chain, and stack.
* **Returns:** False if function, proxy actor, or its net driver is unavailable; true after routing.
* **Behavior:** Calls the proxy's `UNetDriver::ProcessRemoteFunction`, passing the proxy as actor context and this UObject as the subobject.

### `GetNetworkProxyActor`
```cpp
AActor* GetNetworkProxyActor() const;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** Cached outer actor or `nullptr` if there is none/it is no longer valid.
* **Behavior:** When the weak cache is invalid, attempts `GetTypedOuter<AActor>()` and caches it weakly.

## Lifecycle & Usage Notes

Use a UObject outered to a replicated actor; a plain UObject outer chain with no actor causes local callspace and makes remote dispatch fail. The proxy actor must have an active net driver. This class routes function calls only and does not declare replicated properties or lifetime registration.

## Related
* [Networking and Replication](limen-core-system-networking-and-replication.md)
* [Quick Start](limen-core-quickstart-networking-and-replication.md)