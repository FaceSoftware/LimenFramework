# ULimenOnlineManagerInterface

 | |
 :--- | :--- |
 **Module** | `LimenOnlineManager` |
 **Header** | `#include "Interfaces/LimenOnlineManagerInterface.h"` |
 **Inherits** | `UInterface` |
 **Reflection** | `UINTERFACE(NotBlueprintable)` |

## Purpose & Role

`ULimenOnlineManagerInterface` is the Unreal reflection wrapper paired with the C++ `ILimenOnlineManagerInterface` contract. Unreal uses this `UInterface` type to expose interface identity to reflection and object/interface checks; the operation declarations and C++ implementation contract live on `ILimenOnlineManagerInterface`.

The wrapper has no additional properties or functions. `NotBlueprintable` indicates that this interface is not intended to be implemented by Blueprint classes; C++ implementers provide the methods declared on the paired interface.

## Lifecycle & Usage Notes

This is a reflection marker type and does not own state or a runtime lifecycle. Use `ILimenOnlineManagerInterface` when implementing or calling the lobby contract in C++; use the wrapper as required by Unreal reflection/interface metadata. The module's concrete implementation is `ULimenSteamOnlineManager`.

## Related
* [C++ Interface Contract](limen-online-manager-api-i-limen-online-manager-interface.md)
* [Steam Online Manager](limen-online-manager-api-u-limen-steam-online-manager.md)
* [Module Overview](limen-online-manager-overview.md)