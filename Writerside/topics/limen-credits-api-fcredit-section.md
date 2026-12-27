# FCreditSection

| |
:--- | :--- |
**Module** | `LimenCredits` |
**Header** | `#include "Developer/LimenCreditsDeveloperSettings.h"` |
**Inherits** | None (plain reflected struct) |
**Reflection** | `USTRUCT(BlueprintType)` |

## Purpose & Role

`FCreditSection` is the data record for one labeled group of credit entries. `ULimenCreditsDeveloperSettings` stores an array of these records, allowing a project to configure a section heading and the `FText` entries associated with that heading.

The struct supplies data only. It does not render text, manage ordering beyond its position in the containing array, or implement a display widget. C++ and Blueprint consumers can use the reflected struct to read or edit the configured section data.

## Properties

Name | Type | Default | Specifiers | Description |
:--- | :--- | :--- | :--- | :--- |
`Section` | `FText` | Default-constructed empty text | `EditAnywhere, BlueprintReadOnly` | The localized heading associated with this group. It is editable wherever the settings struct is exposed and is read-only to Blueprint graphs. |
`Credits` | `TArray<FText>` | Default-constructed empty array | `EditAnywhere, BlueprintReadOnly` | The ordered credit-entry text values for the section. The struct does not impose additional validation or transform these entries. |

## Lifecycle & Usage Notes

This is a value-type data structure, not a `UObject`; it has no independent engine lifecycle, delegates, or cleanup requirements. Its usual owner is an element of `ULimenCreditsDeveloperSettings::CreditsSections`.

```cpp
FCreditSection Section;
Section.Section = FText::FromString(TEXT("Development"));
Section.Credits.Add(FText::FromString(TEXT("Example Contributor")));
```

## Related
* [Credits Data System](limen-credits-system-credits-data.md)
* [Credits Data Quick Start](limen-credits-quickstart-credits-data.md)
* [Developer Settings API](limen-credits-api-ulimen-credits-developer-settings.md)