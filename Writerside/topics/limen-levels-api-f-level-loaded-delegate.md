# FLevelLoadedDelegate

| |
:--- | :--- |
**Module** | `LimenLevels` |
**Header** | `#include "Subsystems/LimenLevelManagerSubsystem.h"` |
**Inherits** | None (dynamic delegate type) |
**Reflection** | `DECLARE_DYNAMIC_DELEGATE_OneParam` |

## Purpose & Role

`FLevelLoadedDelegate` is a Blueprint-compatible dynamic single-cast delegate signature carrying a pointer to a loaded `UWorld`. It is declared alongside the level manager API, but the current LimenLevels implementation does not store, bind, or execute this delegate. It therefore does not report completion for any of the subsystem's travel methods.

## Delegates & Events

Name | Signature | When It Fires |
:--- | :--- | :--- |
`FLevelLoadedDelegate` | `void(UWorld* LoadedLevel)` | It does not fire by itself. The module currently contains no binding or execution site. |

## Lifecycle & Usage Notes

This is a delegate type, not an event source or a subsystem property. The header declaration is `DECLARE_DYNAMIC_DELEGATE_OneParam(FLevelLoadedDelegate, UWorld*, LoadedLevel)`. There is no module-provided lifecycle or travel callback associated with it at present.

## Related

* [Level Travel](limen-levels-system-level-travel.md)
* [Quick Start: Level Travel](limen-levels-quickstart-level-travel.md)
* [Module Overview](limen-levels-overview.md)
* [`ULimenLevelManagerSubsystem`](limen-levels-api-ulimen-level-manager-subsystem.md)