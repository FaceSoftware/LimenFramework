# ELimenLoadingScreenBehaviour

 | |
 :--- | :--- |
 **Module** | `LimenLevelTransitions` |
 **Header** | `#include "Objects/LimenLoadingScreenParameters.h"` |
 **Inherits** | None (scoped enum with underlying type `uint8`) |
 **Reflection** | `UENUM()` |

## Purpose & Role

`ELimenLoadingScreenBehaviour` describes when a loading screen may end. It is stored by `ULimenLoadingScreenParameters` and is consumed by the MoviePlayer liaison after PSO and asynchronous-initializer work completes. The enum has three states, from automatic minimum-time completion through user-dismissable to indefinitely persistent.

The Lyra-like liaison does not currently inspect this enum, so selecting its behavior values does not change that backend's hide policy. See [the parameters API](limen-level-transitions-api-ulimen-loading-screen-parameters.md) and [Lyra-like liaison API](limen-level-transitions-api-ulimen-lyra-like-loading-screen-liaison.md).

## Values

 Name | Value | Description |
 :--- | :--- | :--- |
 `Timed` | `0` (first enumerator) | The MoviePlayer screen proceeds to hide after its loading work is done and minimum display time has elapsed. `CanEverBeDismissed()` returns `false`; no skip input processor is registered. |
 `Dismissable` | `1` | The MoviePlayer screen can be dismissed with a configured non-repeat input after its loading work has completed; it also has the minimum display time configuration for the automatic hide phase. |
 `Persistent` | `2` | The MoviePlayer screen is held after loading work completes until dismissed. It does not automatically proceed to the timed hide phase. |

The enum is declared with `uint8` underlying storage. Numeric values above follow declaration order; no explicit numeric assignments are present in the header.

## Lifecycle & Usage Notes

Set the value through the `Behaviour` property on a `ULimenLoadingScreenParameters` asset. The MoviePlayer backend checks the value when deciding whether to install the skip processor and whether automatic hiding is allowed. A persistent screen can still be dismissed because `CanEverBeDismissed()` returns true for it. The Lyra-like backend currently ignores both the behavior and dismissal-key configuration.

## Related
* [Loading Screens System](limen-level-transitions-system-loading-screen.md)
* [Loading Screen Quick Start](limen-level-transitions-quickstart-loading-screen.md)
* [Loading Screen Parameters API](limen-level-transitions-api-ulimen-loading-screen-parameters.md)
* [MoviePlayer Liaison API](limen-level-transitions-api-ulimen-movie-player-loading-screen-liaison.md)