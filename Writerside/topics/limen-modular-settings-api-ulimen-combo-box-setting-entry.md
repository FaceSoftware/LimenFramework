# ULimenComboBoxSettingEntry

 | |
 :--- | :--- |
 **Module** | `LimenModularSettings` |
 **Header** | `#include "UMG/LimenComboBoxSettingEntry.h"` |
 **Inherits** | `UWidget` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenComboBoxSettingEntry` is a UMG wrapper around an `SComboBox` whose choices are `FSelectionSettingEntry` values. It owns the option objects and selected state, renders each option with either a user-provided widget or a default text/tooltip row, and exposes Blueprint-callable operations and dynamic delegates for selection and opening events.

The widget supports authored default options and selected option ID. Its Slate objects are constructed in `RebuildWidget()` and released when Slate resources are released. Styling members marked deprecated in the header remain serialized/editor properties; getters/setters are the supported access path where provided.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `DefaultOptions` | `TArray<FSelectionSettingEntry>` | Empty | Private `EditAnywhere`, Category `Content` | Authored options inserted after property initialization and after loading. |
| `SelectedOptionId` | `FName` | Empty | Private `EditAnywhere, FieldNotify`, Category `Content` | Identifier of the selected option; field notification is broadcast when selection code changes it. |
| `WidgetStyle` | `FComboBoxStyle` | Engine runtime style (editor style for editor widgets) | `EditAnywhere, BlueprintReadWrite, Getter, Setter`, Category `Style` | Style for the combo-box control. |
| `ItemStyle` | `FTableRowStyle` | Engine runtime row style (editor style for editor widgets) | Deprecated direct property; `EditAnywhere, BlueprintReadWrite, Getter, Setter`, Category `Style` | Style for each option row. Use `GetItemStyle`/`SetItemStyle`. |
| `ScrollBarStyle` | `FScrollBarStyle` | Engine runtime scrollbar style | Deprecated direct property; `EditAnywhere, BlueprintReadOnly, Getter`, Category `Style` | Scrollbar style copied when the Slate widget is constructed; no runtime setter. |
| `ContentPadding` | `FMargin` | `(4, 2)` | Deprecated direct property; `EditAnywhere, BlueprintReadWrite, Getter, Setter`, Category `Content` | Padding around selected combo-box content. |
| `MaxListHeight` | `float` | `450.f` | `EditAnywhere, BlueprintReadWrite, Getter, Setter`, Category `Content` | Maximum height of the expanded list. |
| `HasDownArrow` | `bool` | `true` | Deprecated direct property; `EditAnywhere, BlueprintReadWrite, Getter, Setter`, Category `Content` | Whether the control generates a down arrow. |
| `EnableGamepadNavigationMode` | `bool` | `true` (set false for assets older than the controller-support custom version) | Deprecated direct property; `EditAnywhere, BlueprintReadWrite, Getter, Setter`, Category `Content` | Whether directional navigation requires combo-box activation. |
| `Font` | `FSlateFontInfo` | Default widget font, size 16, Bold (not loaded on dedicated servers) | Deprecated direct property; `EditAnywhere, BlueprintReadOnly, Getter`, Category `Style` | Font for the fallback text row; fixed at construction. |
| `ForegroundColor` | `FSlateColor` | Initialized from item style text color | Deprecated direct property; `EditAnywhere, BlueprintReadOnly, Getter`, Category `Style` | Foreground color used by the combo box; fixed during widget construction. |
| `bIsFocusable` | `bool` | `true` | Deprecated direct property; `EditAnywhere, BlueprintReadOnly, Getter`, Category `Interaction` | Whether the control supports keyboard focus. |
| `OnGenerateEntryWidgetEvent` | `FGenerateWidgetForSettingEntry` | Unbound | Public delegate property, Category `Events` | Optional callback that returns a custom widget for an option. |
| `OnSelectionChanged` | `FOnSelectionChangedEvent` | Empty | Public `BlueprintAssignable`, Category `Events` | Notifies Blueprint listeners of a changed/selected entry and selection source. |
| `OnOpening` | `FOnOpeningEvent` | Empty | Public `BlueprintAssignable`, Category `Events` | Notifies listeners when the option list opens. |
| `Options` | `TArray<TSharedPtr<FSelectionSettingEntry>>` | Empty | Protected C++ member | Option objects referenced by the Slate combo box. |
| `MyComboBox` | `TSharedPtr<SComboBox<TSharedPtr<FSelectionSettingEntry>>>` | Invalid | Protected C++ member | Underlying Slate combo box. |
| `ComboBoxContent` | `TSharedPtr<SBox>` | Invalid | Protected C++ member | Container displaying the current selection. |
| `CurrentOptionPtr` | `TSharedPtr<FSelectionSettingEntry>` | Invalid | Protected C++ member | Currently selected option object. |

## Functions

### `ULimenComboBoxSettingEntry`
```cpp
explicit ULimenComboBoxSettingEntry(const FObjectInitializer& ObjectInitializer = FObjectInitializer());
```
* **Specifiers:** C++ constructor
* **Behavior:** Initializes runtime/editor styles, foreground color, focusability, padding, list height, arrow and gamepad mode. On non-dedicated servers loads the default widget font at size 16 and bold weight.

### Option management
```cpp
void AddOption(const FSelectionSettingEntry& Option);
bool RemoveOption(const FName& OptionId);
int32 FindOptionIndex(const FName& OptionId) const;
FSelectionSettingEntry GetOptionAtIndex(int32 Index) const;
void ClearOptions();
void ClearSelection();
void RefreshOptions();
```
* **Specifiers:** These option methods are `UFUNCTION(BlueprintCallable, Category = "ComboBox")`.
* **Parameters:** Options are identified by `FSelectionSettingEntry::Id`; index access uses a zero-based array index.
* **Returns:** `RemoveOption()` indicates whether an ID was present; `FindOptionIndex()` returns `-1` if absent; `GetOptionAtIndex()` returns a default-constructed entry for an invalid index.
* **Behavior:** `AddOption()` creates a shared copy and refreshes Slate. Removing a selected option clears the selection before removal. `ClearOptions()` clears selection and the array. `ClearSelection()` resets the selected shared pointer, tells Slate to clear, clears displayed content, and resets `SelectedOptionId` to `NAME_None` with a field-value notification when it was set. Refresh only calls the Slate control if it exists.

### Selection operations
```cpp
void SetSelectedOption(const FName& OptionId);
void SetSelectedIndex(int32 Index);
FSelectionSettingEntry GetSelectedOption() const;
int32 GetSelectedIndex() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category = "ComboBox")`.
* **Parameters:** An option ID or valid zero-based index.
* **Returns:** Selected entry or default entry if none; selected index or `-1` if no current option.
* **Behavior:** ID selection resolves to an index; unknown IDs result in an invalid index and no change. Index selection ignores invalid indices. For a valid option with an ID different from `SelectedOptionId`, it broadcasts field-value change, updates the ID, and updates Slate/content if constructed; before content construction it routes through the selection handler. The same ID short-circuits.

### `GetOptionCount`, `IsOpen`
```cpp
int32 GetOptionCount() const;
bool IsOpen() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category = "ComboBox")`.
* **Returns:** Number of option objects; whether a valid Slate control is currently open.

### Slate lifecycle
```cpp
virtual void ReleaseSlateResources(bool bReleaseChildren) override;
virtual TSharedRef<SWidget> RebuildWidget() override;
```
* **Specifiers:** `ReleaseSlateResources()` is a public visual-interface override; `RebuildWidget()` is a protected `UWidget` override.
* **Behavior:** `RebuildWidget()` resolves the initial ID, constructs an `SComboBox`, binds option generation/selection/opening handlers and style/content options, then generates initial selected content when the ID resolves. `ReleaseSlateResources()` calls the parent and resets the combo and content shared references.

### Content and interaction settings
```cpp
void SetContentPadding(FMargin InPadding);
FMargin GetContentPadding() const;
bool IsEnableGamepadNavigationMode() const;
void SetEnableGamepadNavigationMode(bool InEnableGamepadNavigationMode);
bool IsHasDownArrow() const;
void SetHasDownArrow(bool InHasDownArrow);
float GetMaxListHeight() const;
void SetMaxListHeight(float InMaxHeight);
```
* **Specifiers:** C++ methods
* **Behavior:** Getters return the corresponding property. Setters update the property and, if Slate exists, forward to the live combo box (button padding, gamepad mode, arrow visibility, or maximum height).

### Style and appearance accessors
```cpp
const FSlateFontInfo& GetFont() const;
const FComboBoxStyle& GetWidgetStyle() const;
void SetWidgetStyle(const FComboBoxStyle& InWidgetStyle);
const FTableRowStyle& GetItemStyle() const;
void SetItemStyle(const FTableRowStyle& InItemStyle);
const FScrollBarStyle& GetScrollBarStyle() const;
bool IsFocusable() const;
FSlateColor GetForegroundColor() const;
```
* **Specifiers:** C++ methods
* **Behavior:** Getters return the configured style/font/appearance fields. Style setters store the value and invalidate live combo or row style. There is no public setter for scrollbar style, font, focusability, or foreground color; these have protected initialization helpers.

### UObject lifecycle
```cpp
virtual void PostInitProperties() override;
virtual void Serialize(FArchive& Ar) override;
virtual void PostLoad() override;
```
* **Specifiers:** UObject overrides
* **Behavior:** `PostInitProperties()` adds each configured default option. `Serialize()` registers the editor object custom version. `PostLoad()` adds the configured defaults and turns gamepad navigation mode off for assets older than `ComboBoxControllerSupportUpdate`.

### `GetPaletteCategory`
```cpp
virtual const FText GetPaletteCategory() override;
```
* **Specifiers:** `WITH_EDITOR` override
* **Returns:** Localized `Input` category.

### Protected option-generation/event hooks
```cpp
void UpdateOrGenerateWidget(TSharedPtr<FSelectionSettingEntry> Item);
virtual TSharedRef<SWidget> HandleGenerateWidget(TSharedPtr<FSelectionSettingEntry> Item) const;
virtual void HandleSelectionChanged(TSharedPtr<FSelectionSettingEntry> Item, ESelectInfo::Type SelectionType);
virtual void HandleOpening();
```
* **Specifiers:** Protected C++ methods
* **Behavior:** Updates the default selected text or replaces its content with a generated widget. The generation handler calls `OnGenerateEntryWidgetEvent` outside design time and uses the returned widget when non-null; otherwise it creates a text row with option display text and description tooltip. The selection handler updates pointer/field-notify state, refreshes displayed content, and broadcasts `OnSelectionChanged` outside design time. Opening broadcasts `OnOpening`.

### Protected initialization helpers
```cpp
void InitScrollBarStyle(const FScrollBarStyle& InScrollBarStyle);
void InitFont(const FSlateFontInfo& InFont);
void InitIsFocusable(bool InIsFocusable);
void InitForegroundColor(const FSlateColor& InForegroundColor);
```
* **Specifiers:** Protected C++ methods
* **Behavior:** Set construction-time properties and ensure the Slate combo has not already been created. They do not update a live widget.

## Delegates & Events

| Name | Signature | When It Fires |
| :--- | :--- | :--- |
| `OnGenerateEntryWidgetEvent` | `UWidget*(FSelectionSettingEntry)` | Executed for option rendering outside design time; a non-null returned widget is used. |
| `OnSelectionChanged` | `(const FSelectionSettingEntry&, ESelectInfo::Type)` | On Slate selection changes outside design time, including direct programmatic selection routed to the handler. |
| `OnOpening` | `()` | When the underlying combo-box opening callback runs. |

## Lifecycle & Usage Notes

Option IDs should be unique for unambiguous selection lookup. `SetSelectedOption()` does nothing for unknown IDs; it does not clear an existing selection. `ClearSelection()` clears the selected ID, so a later selection of the same option is treated as a change. The scroll-bar style, font, focusability, and foreground color are configured before Slate construction and have no corresponding runtime setters.

## Related
* [Settings Widgets System](limen-modular-settings-system-settings-widgets.md)
* [Quick Start: Settings Widgets](limen-modular-settings-quickstart-settings-widgets.md)
* [FSelectionSettingEntry API](limen-modular-settings-api-f-selection-setting-entry.md)
* [ULimenSelectionSettingWidget API](limen-modular-settings-api-ulimen-selection-setting-widget.md)