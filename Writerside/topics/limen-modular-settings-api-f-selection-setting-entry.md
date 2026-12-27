# FSelectionSettingEntry

 | |
 :--- | :--- |
 **Module** | `LimenModularSettings` |
 **Header** | `#include "Settings/LimenSelectionSetting.h"` |
 **Inherits** | None |
 **Reflection** | `USTRUCT(BlueprintType)` |

## Purpose & Role

`FSelectionSettingEntry` is a choice identifier plus localized presentation data. Selection settings and the combo-box widget share it so options compare by identifier while retaining display and description text. Methods are inline in the public header; there is no separate implementation in `Private/`.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `Id` | `FName` | Default-constructed | `EditAnywhere, BlueprintReadWrite` | Identifier used for equality and lookup. Text constructors derive it from lower-cased display text. |
| `SettingEntryDisplayText` | `FText` | Empty | `EditAnywhere, BlueprintReadWrite` | Localized label displayed in the UI. |
| `SettingEntryDescriptionText` | `FText` | Empty | `EditAnywhere, BlueprintReadWrite` | Localized description; used as the default combo option tooltip. |

## Functions

### `GetDeterministicId`
```cpp
static FName GetDeterministicId(const FString& EntryText);
```
* **Specifiers:** C++ static
* **Parameters:** `EntryText` — Text used to derive an ID.
* **Returns:** `FName("setting_entry_" + EntryText.ToLower())`.
* **Behavior:** Produces the same ID for the same lower-cased text; generated IDs can change when display text is translated.

### Constructors
```cpp
FSelectionSettingEntry();
explicit FSelectionSettingEntry(const FName& InId);
explicit FSelectionSettingEntry(const FString& EntryText, const FString& DescriptionText = TEXT(""));
explicit FSelectionSettingEntry(const FText& EntryText, const FText& DescriptionText = FText());
```
* **Specifiers:** C++ constructors
* **Behavior:** Default construction leaves fields empty; the `FName` overload sets only `Id`; string and text overloads assign display/description and derive `Id` from the display text's string form.

### `operator==`
```cpp
bool operator==(const FSelectionSettingEntry& Other) const;
bool operator==(const FName& InId) const;
```
* **Specifiers:** C++ operators
* **Returns:** Whether IDs match. Display and description text are not compared.

### `DisplayTextToString`, `DisplayText`
```cpp
FString DisplayTextToString() const;
FText DisplayText() const;
```
* **Specifiers:** C++ only
* **Returns:** The display text converted to `FString`, or the localized `FText` itself.

## Lifecycle & Usage Notes

Prefer authored `FName` identifiers when IDs must remain stable across localization. Equality against either an entry or an `FName` uses only `Id`, which is also how `ULimenSelectionSetting` checks membership.

## Related
* [Selection Setting API](limen-modular-settings-api-ulimen-selection-setting.md)
* [Settings Widgets System](limen-modular-settings-system-settings-widgets.md)
* [Module Overview](limen-modular-settings-overview.md)