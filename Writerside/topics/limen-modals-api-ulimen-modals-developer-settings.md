# ULimenModalsDeveloperSettings

 | |
 :--- | :--- |
 **Module** | `LimenModals` |
 **Header** | `#include "Developer/LimenModalsDeveloperSettings.h"` |
 **Inherits** | `UDeveloperSettings` |
 **Reflection** | `UCLASS(Config="Limen")` |

## Purpose & Role

`ULimenModalsDeveloperSettings` stores the widget classes used by the three modal request types. Project configuration chooses a confirmation, consent, and timed widget class independently, allowing the system's callers to request a modal by purpose without selecting its visual implementation themselves.

Each setting is a soft class pointer to `ULimenGenericModalWidget`. The subsystem reads the default settings object and synchronously loads the matching class when a display request is made. The settings class does not provide fallback widget classes, and the module ships no concrete modal widget.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `ConfirmationModalClass` | `TSoftClassPtr<ULimenGenericModalWidget>` | Unset (empty soft class reference) | `EditAnywhere, Config, Category="Limen|Modals"` | Widget class loaded for confirmation requests. |
 `ConsentModalClass` | `TSoftClassPtr<ULimenGenericModalWidget>` | Unset (empty soft class reference) | `EditAnywhere, Config, Category="Limen|Modals"` | Widget class loaded for consent requests. |
 `TimedModalClass` | `TSoftClassPtr<ULimenGenericModalWidget>` | Unset (empty soft class reference) | `EditAnywhere, Config, Category="Limen|Modals"` | Widget class loaded for timed requests. |

## Functions

### `ULimenModalsDeveloperSettings`

```cpp
ULimenModalsDeveloperSettings();
```
* **Specifiers:** C++ constructor
* **Parameters:** None.
* **Returns:** A settings object.
* **Behavior:** Sets the settings section name displayed in project settings to `Limen - Modals System`. It does not assign default widget classes.

## Lifecycle & Usage Notes

Configure a concrete `ULimenGenericModalWidget` subclass for each modal type used by the project. The settings fields are saved as `Limen` config values and are editable in the `Limen|Modals` category. The subsystem synchronously calls `LoadSynchronous()` on the selected soft class for each request; an unset, abstract, or otherwise unusable class yields no modal (`nullptr` from the subsystem).

## Related
* [Parent System](limen-modals-system-modal-dialogs.md)
* [Quick Start](limen-modals-quickstart-modal-dialogs.md)