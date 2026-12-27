# EBP_ThreadPriority

| |
:--- | :--- |
**Module** | `LimenThreadPool` |
**Header** | `#include "Developer/LimenThreadPoolDeveloperSettings.h"` |
**Inherits** | `enum class : uint8` |
**Reflection** | `UENUM()` |

## Purpose & Role

`EBP_ThreadPriority` lists the worker-thread priority choices stored by `ULimenThreadPoolDeveloperSettings::ThreadsPriority`. When each worker is created, the subsystem casts the configured enum value to Unreal's `EThreadPriority` and passes it to `FRunnableThread::Create`.

Choose a value through the developer settings rather than treating this enum as a job-level scheduling control: it sets thread priority for the pool's workers, not the order of queued jobs. The enum has no `BlueprintType` specifier in its declaration.

## Values

| Name | Value | Description |
| :--- | :--- | :--- |
| `Normal` | `0x000` | Standard worker priority; this is the settings default. |
| `AboveNormal` | `0x001` | Priority above normal. |
| `BelowNormal` | `0x002` | Priority below normal. |
| `Highest` | `0x003` | Highest supported worker priority. |
| `Lowest` | `0x004` | Lowest supported worker priority. |
| `SlightlyBelowNormal` | `0x005` | Slightly below normal worker priority. |
| `TimeCritical` | `0x006` | Time-critical worker priority. |

## Lifecycle & Usage Notes

The setting is read when the subsystem creates its workers. The implementation converts the stored value with `static_cast<EThreadPriority>` and does not perform an additional range check before creating a thread.

## Related
* [Developer Settings API](limen-thread-pool-api-ulimen-thread-pool-developer-settings.md)
* [Thread-Pool Subsystem API](limen-thread-pool-api-ulimen-thread-pool-subsystem.md)
* [Module Overview](limen-thread-pool-overview.md)