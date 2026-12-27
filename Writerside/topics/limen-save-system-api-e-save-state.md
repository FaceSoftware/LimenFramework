# ESaveState

 | |
 :--- | :--- |
 **Module** | `LimenSaveSystem` |
 **Header** | `#include "Subsystems/LimenSaveSubsystem.h"` |
 **Inherits** | None |
 **Reflection** | `UENUM(BlueprintType)` |

## Purpose & Role

`ESaveState` names the progress/result states broadcast by `ULimenSaveSubsystem::OnSaveStateChanged` for asynchronous slot operations. It is an event payload, not a stored subsystem property: consumers should track the values they need from the delegate. Synchronous save and load calls do not broadcast this enum.

## Values

 Name | Underlying Value | Description |
 :--- | :--- | :--- |
 `Undefined` | `0` | No save/load state has been reported yet; the subsystem does not broadcast it during initialization. |
 `Saving` | `1` | An asynchronous save request has started. |
 `SavingComplete` | `2` | An asynchronous save completed successfully. |
 `Loading` | `3` | An asynchronous load request has started. |
 `LoadingComplete` | `4` | An asynchronous load returned data that casts to `ULimenSaveData`. |
 `SavingFailed` | `5` | An asynchronous save completed with failure. |
 `LoadingFailed` | `6` | An asynchronous load returned no usable `ULimenSaveData`. |

The enum has underlying type `uint8`; the values above follow its declared order and are implicit enumerator values.

## Lifecycle & Usage Notes

Bind to `ULimenSaveSubsystem::OnSaveStateChanged` to observe these values. The subsystem broadcasts start before dispatching the engine async operation, then broadcasts the result before invoking the caller's completion callback. If subsystem teardown suppresses the engine completion handler, no terminal state is emitted.

## Related
* [Slot Persistence](limen-save-system-system-slot-persistence.md)
* [Quick Start](limen-save-system-quickstart-slot-persistence.md)
* [`ULimenSaveSubsystem` API Reference](limen-save-system-api-ulimen-save-subsystem.md)