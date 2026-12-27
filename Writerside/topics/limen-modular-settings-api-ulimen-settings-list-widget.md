# ULimenSettingsListWidget

 | |
 :--- | :--- |
 **Module** | `LimenModularSettings` |
 **Header** | `#include "UMG/LimenModularSettingsListWidget.h"` |
 **Inherits** | `UWidget` |
 **Reflection** | `UCLASS(Blueprintable, BlueprintType)` |

## Purpose & Role

`ULimenSettingsListWidget` builds a scrollable UI from a configured `ULimenModularSettingsSubsystem`. It groups settings by the storage subsystem's alphabetical categories, selects an entry-widget class from a setting-class mapping, binds each created widget to its setting, and arranges category headings and entries using the authored alignment and typography properties.

The configured subsystem is resolved against the owning local player by exact class equality. If the subsystem or player context is not available, rebuilding returns an empty scroll box. Entries are created with the subsystem's current player controller as their widget owner.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `ModularSettingsSubsystem` | `TSubclassOf<ULimenModularSettingsSubsystem>` | Unset | Protected `EditAnywhere`, Category `Settings Subsystem` | Exact subsystem class to locate on the local player. |
| `SettingWidgetClasses` | `TMap<TSubclassOf<ULimenSetting>, TSubclassOf<ULimenSettingWidget>>` | Empty | Protected `EditAnywhere`, Category `Settings Display`, `AllowAbstract=true` | Maps setting classes to display-widget classes; first matching map entry is used. |
| `SettingVerticalAlignment` | `TEnumAsByte<EVerticalAlignment>` | `VAlign_Top` | Protected `EditAnywhere`, Category `Settings` | Vertical alignment for entries within category boxes. |
| `SettingHorizontalAlignment` | `TEnumAsByte<EHorizontalAlignment>` | `HAlign_Fill` | Protected `EditAnywhere`, Category `Settings` | Horizontal alignment for entries. |
| `CategoryVerticalAlignment` | `TEnumAsByte<EVerticalAlignment>` | `VAlign_Top` | Protected `EditAnywhere`, Category `Categories` | Vertical alignment of category containers in the scroll box. |
| `CategoryHorizontalAlignment` | `TEnumAsByte<EHorizontalAlignment>` | `HAlign_Fill` | Protected `EditAnywhere`, Category `Categories` | Horizontal alignment of category containers. |
| `CategoryTextColor` | `FSlateColor` | Default-constructed | Protected `EditAnywhere`, Category `Categories` | Category heading tint. |
| `CategoryFont` | `FSlateFontInfo` | Default-constructed | Protected `EditAnywhere`, Category `Categories` | Category heading font. |
| `CategoryTextJustification` | `TEnumAsByte<ETextJustify::Type>` | `Left` | Protected `EditAnywhere`, Category `Categories` | Category heading justification. |
| `CategoryTextMargin` | `FMargin` | Default-constructed | Protected `EditAnywhere`, Category `Categories` | Margin around category heading text. |
| `SettingEntries` | `TArray<TWeakObjectPtr<ULimenSettingWidget>>` | Empty | Private C++ member | Weak references used when constructing sequential navigation. |
| `Subsystem` | `TWeakObjectPtr<ULimenModularSettingsSubsystem>` | Unset | Private C++ member | Resolved subsystem whose categories and settings are displayed. |

## Functions

### `ULimenSettingsListWidget`
```cpp
ULimenSettingsListWidget();
```
* **Specifiers:** C++ constructor
* **Behavior:** Defaults both category and entry vertical alignment to top, horizontal alignment to fill, and category text justification to left.

### `RebuildWidget`
```cpp
virtual TSharedRef<SWidget> RebuildWidget() override;
```
* **Specifiers:** Protected `UWidget` override
* **Behavior:** Clears its previous generated-entry references, resolves the subsystem, and creates a vertical scroll box. It returns an empty scroll box if the subsystem is unresolved or no owning/current player controller is available. Otherwise it creates alphabetically ordered category headings, looks up a matching widget class for each setting, skips settings without a mapping or widgets that fail to create, binds valid widgets, and stores weak references. It then configures keyboard navigation and returns the scroll box.

### `AreParamsValid`
```cpp
virtual bool AreParamsValid() const;
```
* **Specifiers:** Protected virtual method
* **Returns:** Whether the cached subsystem weak pointer is valid; it does not separately validate the entry-widget map or controller.

### `ResolveSubsystem`
```cpp
virtual void ResolveSubsystem();
```
* **Specifiers:** Protected virtual method
* **Behavior:** Returns if no subsystem class is configured. Gets the owning local player, falling back to the world's first local player; returns if neither is available. Copies that player's modular-settings subsystem array, searches for an exact class match, and stores the result or clears the cached weak pointer.

### `ResolveNavigation`
```cpp
virtual void ResolveNavigation();
```
* **Specifiers:** Protected virtual method
* **Behavior:** Returns if there are no generated entries. Connects the first and last entries as a wraparound pair, stops left/right navigation, links entries sequentially up/down, and builds navigation starting at the first widget.

### `GetSettingWidget`
```cpp
TSubclassOf<ULimenSettingWidget> GetSettingWidget(const ULimenSetting* Setting);
```
* **Specifiers:** Private C++ method
* **Parameters:** `Setting` — Managed instance to display.
* **Returns:** Value widget class from the first mapping whose key class matches `Setting->IsA(...)`; `nullptr` if none match.

## Lifecycle & Usage Notes

Configure the exact local-player subsystem class and add widget mappings for each setting family; settings without a matching mapping are omitted. If the subsystem does not expose a current controller, the widget falls back to `GetOwningPlayer()` and returns an empty list if that is also unavailable. Rebuilding clears the tracked entry references before constructing the new list. The mapping is searched for the first matching class while iterating a `TMap`, so do not rely on an ordering among overlapping base/derived setting keys.

## Related
* [Settings Widgets System](limen-modular-settings-system-settings-widgets.md)
* [Quick Start: Settings Widgets](limen-modular-settings-quickstart-settings-widgets.md)
* [ULimenSettingWidget API](limen-modular-settings-api-ulimen-setting-widget.md)
* [ULimenModularSettingsSubsystem API](limen-modular-settings-api-ulimen-modular-settings-subsystem.md)