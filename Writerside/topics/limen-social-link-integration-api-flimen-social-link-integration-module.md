# FLimenSocialLinkIntegrationModule

| |
:--- | :--- |
**Module** | `LimenSocialLinkIntegration` |
**Header** | `#include "LimenSocialLinkIntegration.h"` |
**Inherits** | `IModuleInterface` |
**Reflection** | Plain C++ |

## Purpose & Role

`FLimenSocialLinkIntegrationModule` is the Unreal module interface and entry point for the `LimenSocialLinkIntegration` runtime module. Unreal's module manager owns the module instance and invokes its lifecycle hooks when the module is loaded and unloaded. This type does not provide social-link lookup or storage; those responsibilities belong to [`ULimenSocialLinkSettings`](limen-social-link-integration-api-ulimen-social-link-settings.md).

Game code should not instantiate this class. The module is registered through `IMPLEMENT_MODULE` in the module's implementation file.

## Functions

### `StartupModule`

```cpp
virtual void StartupModule() override;
```

* **Specifiers:** C++ only; overrides `IModuleInterface::StartupModule()`.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** The implementation is empty. Loading the module currently performs no additional registration or initialization work.

### `ShutdownModule`

```cpp
virtual void ShutdownModule() override;
```

* **Specifiers:** C++ only; overrides `IModuleInterface::ShutdownModule()`.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** The implementation is empty. The module currently has no resources or state to release during unload.

## Lifecycle & Usage Notes

The module manager calls `StartupModule()` after loading the module and `ShutdownModule()` before unloading it. Both hooks are no-ops, so consumers should use the social-link settings API rather than trying to create or retain this module object.

## Related

* [Social Links system](limen-social-link-integration-system-social-links.md)
* [Social Links Quick Start](limen-social-link-integration-quickstart-social-links.md)
* [Module Overview](limen-social-link-integration-overview.md)