# ULimenOnlineDeveloperSettings

 | |
 :--- | :--- |
 **Module** | `LimenOnlineChat` |
 **Header** | `#include "Developer/LimenOnlineDeveloperSettings.h"` |
 **Inherits** | `UDeveloperSettings` |
 **Reflection** | `UCLASS(Config=Limen)` |

## Purpose & Role

`ULimenOnlineDeveloperSettings` provides a project settings section for Limen Online chat configuration. Its sole setting is `ChatEncryptionKey`, a GUID described by the source as the key identifier used by chat message encryption. The class stores and exposes that identifier as config-backed settings; the chat implementation inspected here does not perform encryption or consume the value.

Unreal's Developer Settings framework owns and presents the settings object. The overridden naming methods place it in the Project container, Project category, and Limen Online section.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `ChatEncryptionKey` | `FGuid` | Default-constructed GUID | `EditAnywhere, Config` | Config-persisted GUID identifying the encryption key used by chat integrations. This module does not read or apply it in its chat flow. |

## Functions

### `ULimenOnlineDeveloperSettings`

```cpp
ULimenOnlineDeveloperSettings();
```
* **Specifiers:** C++ defaulted constructor
* **Parameters:** None.
* **Returns:** A default-constructed settings object.
* **Behavior:** Uses the compiler-generated default constructor; it adds no initialization beyond the member defaults.

### `GetContainerName`

```cpp
virtual FName GetContainerName() const override;
```
* **Specifiers:** C++ override; not a `UFUNCTION`
* **Parameters:** None.
* **Returns:** `FName("Project")`.
* **Behavior:** Places this settings section in the Project settings container.

### `GetCategoryName`

```cpp
virtual FName GetCategoryName() const override;
```
* **Specifiers:** C++ override; not a `UFUNCTION`
* **Parameters:** None.
* **Returns:** `FName("Project")`.
* **Behavior:** Places this settings section under the Project category.

### `GetSectionName`

```cpp
virtual FName GetSectionName() const override;
```
* **Specifiers:** C++ override; not a `UFUNCTION`
* **Parameters:** None.
* **Returns:** `FName("Limen Online")`.
* **Behavior:** Names the section `Limen Online`.

### `GetSectionText`

```cpp
virtual FText GetSectionText() const override;
```
* **Specifiers:** C++ override; compiled only with `WITH_EDITOR`
* **Parameters:** None.
* **Returns:** `FText::FromString(TEXT("Limen Online"))`.
* **Behavior:** Supplies the localized display title for the settings section in editor builds.

### `GetSectionDescription`

```cpp
virtual FText GetSectionDescription() const override;
```
* **Specifiers:** C++ override; compiled only with `WITH_EDITOR`
* **Parameters:** None.
* **Returns:** `FText::FromString(TEXT("Limen Online settings"))`.
* **Behavior:** Supplies the editor settings section description.

## Lifecycle & Usage Notes

The class is marked `Config=Limen` and the property is marked `Config`, so Unreal's config-backed settings mechanism handles persistence. The section title and description overrides are editor-only; the container, category, and section names are available in regular builds. No separate `.cpp` behavior is declared for this type: the methods are inline in its public header.

## Related
* [Replicated Chat system](limen-online-chat-system-replicated-chat.md)
* [Replicated Chat Quick Start](limen-online-chat-quickstart-replicated-chat.md)
* [LimenOnlineChat module API](limen-online-chat-api-f-limen-online-chat-module.md)