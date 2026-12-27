# LimenBackend

 | |
 :--- | :--- |
 **Plugin** | `LimenOnline` |
 **Module** | `LimenBackend` |
 **Type** | `Runtime` |
 **Loading Phase** | `Default` |
 **Public Dependencies** | `Core`, `HTTP`, `DeveloperSettings` |
 **Private Dependencies** | `CoreUObject`, `Engine`, `Slate`, `SlateCore`, `Json`, `JsonUtilities`, `LimenCore`, `HTTPServer`, `Sockets` |

## Overview

`LimenBackend` connects a game to a web backend over HTTP or HTTPS. Backends are declared in project settings, created once per game instance, and accessed through the `ILimenBackendInterface` C++ contract, so calling code does not depend on a concrete implementation.

The included implementation, `ULimenJsonBackendBridge`, sends JSON requests with configurable default headers and timeouts, limits the number of in-flight requests, cancels outstanding requests when destroyed, and can optionally encrypt request bodies.

The module has one system and a C++ only API. It does not use the Online Subsystem or Steam.

<warning>

The subsystem and JSON bridge headers mark both classes as work in progress. Optional request body encryption is not authenticated and is not a substitute for HTTPS. Details are in [Backend Bridge](limen-backend-system-backend-bridge.md).

</warning>

## Systems

 System | Description |
 :--- | :--- |
 [Backend Bridge](limen-backend-system-backend-bridge.md) | Settings-driven backend creation, ID-based lookup, and asynchronous JSON requests. |

## Quick Start

* [Backend Bridge](limen-backend-quickstart-backend-bridge.md): enable the subsystem, configure a backend, and send a request.

## API Reference

 Type | Kind | Summary |
 :--- | :--- | :--- |
 [`FBackendConfig`](limen-backend-api-f-backend-config.md) | Struct | Endpoint, headers, timeout, key, and request limit. |
 [`FBackendDefinition`](limen-backend-api-f-backend-definition.md) | Struct | Backend ID, implementation class, and configuration. |
 [`FLimenBackendModule`](limen-backend-api-flimen-backend-module.md) | Class | Module entry point. |
 [`ILimenBackendInterface`](limen-backend-api-ilimen-backend-interface.md) | Interface | Configuration and request contract. |
 [`ULimenBackendBridgeSubsystem`](limen-backend-api-ulimen-backend-bridge-subsystem.md) | Game instance subsystem | Creates and resolves backends. |
 [`ULimenBackendDeveloperSettings`](limen-backend-api-ulimen-backend-developer-settings.md) | Developer settings | Project-level configuration. |
 [`ULimenBackendInterface`](limen-backend-api-ulimen-backend-interface.md) | Reflection type | `UINTERFACE` wrapper for the contract. |
 [`ULimenJsonBackendBridge`](limen-backend-api-ulimen-json-backend-bridge.md) | Class | Default JSON over HTTP implementation. |
