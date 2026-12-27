# ULimenCultureSetting

 | |
 :--- | :--- |
 **Module** | `LimenGameSettings` |
 **Header** | `#include "Settings/LimenCultureSetting.h"` |
 **Inherits** | `ULimenSelectionSetting` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenCultureSetting` is a selection setting for the game's display language. It builds its options from cultures with game localization data, presents each culture using its native name, and selects the process's current culture as the default. If the current culture is not among the localized game cultures, it still adds that culture as an option so the default selection remains represented.

When applied, the setting resolves the selected entry's culture identifier through `FInternationalization` and sets that as the current culture. The setting does not declare additional data properties; its choices and default are maintained through the inherited selection-setting state.

## Properties

This class declares no properties or member variables of its own. The selection entries and default-selection identifier it updates are inherited from `ULimenSelectionSetting`.

## Functions

### `ULimenCultureSetting`

```cpp
ULimenCultureSetting();
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Sets the inherited development identifier to `setting_culture`, category to `Language`, display name to `Display Language`, and description to `The language to display.`

### `SetDefaults`

```cpp
virtual void SetDefaults() override;
```
* **Specifiers:** C++ only; public override.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Calls `Super::SetDefaults()`, clears the inherited `PossibleSelections`, and obtains culture names with `ELocalizationLoadFlags::Game`. For each name that resolves to a valid culture, it adds an entry whose ID is the culture name and whose display text is the culture's native name. It then obtains the current culture, creates its corresponding entry if it was not already added, and assigns its ID to `DefaultSelectionId`.

### `ApplySettingImplementation`

```cpp
virtual void ApplySettingImplementation(const bool bUserRequest) override;
```
* **Specifiers:** C++ only; protected override.
* **Parameters:**
  * `bUserRequest` — Indicates request origin to the base contract; this implementation does not inspect it.
* **Returns:** Nothing.
* **Behavior:** Reads the selected entry's `Id`, converts it to a culture name, and resolves it with `FInternationalization::GetCulture`. It asserts that the result is valid with `check`, then has a defensive invalid-pointer early return, and otherwise calls `SetCurrentCulture` with the selected name. Although it retrieves the localized game-culture names into a local array, this apply path does not use that array to filter the selected culture. It does not call the superclass implementation.

## Delegates & Events

This class declares no delegates or events.

## Lifecycle & Usage Notes

`SetDefaults()` must populate the inherited options before a useful selection is available. The list may include only game-localized cultures plus the current culture; applying a selection relies on the culture identifier resolving successfully. The implementation uses global internationalization state, so the effect is process-wide rather than limited to one player or world. The method is synchronous and declares no threading or replication behavior.

## Related

* [Display Language](limen-game-settings-system-culture.md)
* [Quick Start: Display Language](limen-game-settings-quickstart-culture.md)
* [Module Overview](limen-game-settings-overview.md)