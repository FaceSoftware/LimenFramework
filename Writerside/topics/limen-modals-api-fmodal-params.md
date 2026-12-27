# FModalParams

 | |
 :--- | :--- |
 **Module** | `LimenModals` |
 **Header** | `#include "UMG/LimenGenericModalWidget.h"` |
 **Inherits** | None (no base class) |
 **Reflection** | `USTRUCT(BlueprintType)` |

## Purpose & Role

`FModalParams` is the value object used to pass the title and main content of a modal request to `ULimenGenericModalWidget`. It is accepted by the subsystem's display methods and the Blueprint async-action factories, then stored by the widget before its subclass updates its presentation.

The struct exposes both fields to Blueprint and editor serialization. Callers can construct it from invariant `FString` values or provide `FText` values directly to retain their localization history.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `Title` | `FText` | `FText::AsCultureInvariant(TEXT("ModalTitle"))` | `EditAnywhere, BlueprintReadWrite` | Modal title text. The default source literal is `ModalTitle`. |
 `Content` | `FText` | `FText::AsCultureInvariant(TEXT("ModalContent"))` | `EditAnywhere, BlueprintReadWrite` | Main body text displayed by the modal. |

## Functions

### `FModalParams`

```cpp
FModalParams();
```
* **Specifiers:** C++ constructor
* **Parameters:** None.
* **Returns:** A default-initialized parameter value.
* **Behavior:** Uses the in-class defaults for `Title` and `Content`.

### `FModalParams`

```cpp
FModalParams(const FString& InTitle, const FString& InContent);
```
* **Specifiers:** C++ constructor
* **Parameters:**
  * `InTitle` — Title string to convert to `FText`.
  * `InContent` — Content string to convert to `FText`.
* **Returns:** A parameter value initialized with the supplied strings.
* **Behavior:** Converts both strings with `FText::FromString` and stores the resulting values. This overload does not attach a localization namespace/key; use the `FText` overload when supplying localized text.

### `FModalParams`

```cpp
FModalParams(const FText& InTitle, const FText& InContent);
```
* **Specifiers:** C++ constructor
* **Parameters:**
  * `InTitle` — Title text value.
  * `InContent` — Content text value.
* **Returns:** A parameter value initialized with the supplied text values.
* **Behavior:** Copies each `FText` argument into the corresponding property.

## Lifecycle & Usage Notes

The subsystem and async actions pass this struct by const reference. The widget copies the value into its protected `ModalParams` property, then passes that stored value to `ModalParamsUpdated` and the Blueprint `K2_ModalParamsUpdated` event. Values are not validated or normalized by the struct constructors.

## Related
* [Parent System](limen-modals-system-modal-dialogs.md)
* [Quick Start](limen-modals-quickstart-modal-dialogs.md)