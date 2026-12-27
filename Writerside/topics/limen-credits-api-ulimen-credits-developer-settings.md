# ULimenCreditsDeveloperSettings

| |
:--- | :--- |
**Module** | `LimenCredits` |
**Header** | `#include "Developer/LimenCreditsDeveloperSettings.h"` |
**Inherits** | `UDeveloperSettings` |
**Reflection** | `UCLASS(Config=Limen, DefaultConfig)` |

## Purpose & Role

`ULimenCreditsDeveloperSettings` is the project-level source of configured credit sections. Unreal exposes it in Project Settings under the `Game` category and the `Limen Credits` section. Its `CreditsSections` property is config-backed, so projects can edit the array in settings; `FCreditSection` supplies each heading and its associated entries.

The class offers `GetCredits()` as a static C++ and Blueprint-callable read path to the class default object's configured sections. It does not format or display the data and does not provide widget, scrolling, or presentation behavior; callers decide how to render the returned sections.

## Properties

Name | Type | Default | Specifiers | Description |
:--- | :--- | :--- | :--- | :--- |
`CreditsSections` | `TArray<FCreditSection>` | Default-constructed empty array unless supplied by class defaults or configuration | `EditAnywhere, Config` | The ordered sections of the credits data. The editor makes it editable, and the `Config` specifier marks it for persistence through the class's `Limen` config domain. `GetCredits()` reads this property from the class default object. |

## Functions

### `GetCredits`

```cpp
static TArray<FCreditSection> GetCredits();
```

* **Specifiers:** `UFUNCTION(BlueprintCallable)`
* **Parameters:** None.
* **Returns:** A `TArray<FCreditSection>` copied from `GetDefault<ULimenCreditsDeveloperSettings>()->CreditsSections`.
* **Behavior:** Obtains the settings class default object and returns its configured sections by value. It does not modify the settings object or retain a separate cache.

### `GetContainerName`

```cpp
virtual FName GetContainerName() const override;
```

* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** `FName("Project")`.
* **Behavior:** Selects the Project Settings container for this settings class.

### `GetCategoryName`

```cpp
virtual FName GetCategoryName() const override;
```

* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** `FName("Game")`.
* **Behavior:** Places the settings under the Game category in the selected container.

### `GetSectionName`

```cpp
virtual FName GetSectionName() const override;
```

* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** `FName("Limen Credits")`.
* **Behavior:** Supplies the settings section identifier used by the editor.

### `GetSectionText`

```cpp
virtual FText GetSectionText() const;
```

* **Specifiers:** C++ only; declared only when `WITH_EDITOR` is defined
* **Parameters:** None.
* **Returns:** `FText::FromString(TEXT("Limen Credits"))`.
* **Behavior:** Returns the display text for the settings section. The implementation is inline in the public header and is compiled only for editor builds.

## Lifecycle & Usage Notes

The settings object is obtained as a class default object by `GetDefault`; callers do not need to construct or retain a settings instance. `GetCredits()` returns an array value, so changes to that local result do not directly update the config-backed `CreditsSections` property. The source defines no custom initialization, validation, delegate broadcasts, or cleanup behavior. `GetSectionText()` is editor-only.

```cpp
#include "Developer/LimenCreditsDeveloperSettings.h"

const TArray<FCreditSection> CreditSections = ULimenCreditsDeveloperSettings::GetCredits();
```

## Related
* [Credits Data System](limen-credits-system-credits-data.md)
* [Credits Data Quick Start](limen-credits-quickstart-credits-data.md)
* [`FCreditSection` API](limen-credits-api-fcredit-section.md)