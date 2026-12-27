# Settings Widgets

 | |
 :--- | :--- |
 **Module** | `LimenModularSettings` |
 **Entry Point** | `ULimenSettingsListWidget` |
 **Dependencies** | `UMG`, `LimenWidgets` (public); `Slate`, `SlateCore`, `InputCore`, `Engine` (private) |

## Overview & Problem Solved

A settings menu has to follow the set of registered settings without being edited every time one is added. This system builds the menu from a [settings subsystem](limen-modular-settings-system-settings-subsystem.md): one heading per category and one entry widget per setting, chosen by setting class.

The module supplies the list, the base classes for entries, and a combo box for selection entries. It supplies **no visual layout** for an entry. You create the entry widgets. For a single control at a fixed place in a hand-made screen, use a self-binding entry instead of the list.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ULimenSettingsListWidget`](limen-modular-settings-api-ulimen-settings-list-widget.md) | `UWidget` that generates a scrollable, categorized list and links entry navigation. |
 [`ULimenSettingWidget`](limen-modular-settings-api-ulimen-setting-widget.md) | Abstract `ULimenWidget` base for one entry. Binds to a setting and exposes event hooks. |
 [`ULimenValueSettingWidget`](limen-modular-settings-api-ulimen-value-setting-widget.md) | Entry base with a typed `ULimenValueSetting` reference. |
 [`ULimenSelectionSettingWidget`](limen-modular-settings-api-ulimen-selection-setting-widget.md) | Entry base with a typed `ULimenSelectionSetting` reference. |
 [`ULimenComboBoxSettingEntry`](limen-modular-settings-api-ulimen-combo-box-setting-entry.md) | Combo box of `FSelectionSettingEntry` options. It is a plain control and is not bound to a setting. |

```text
ULimenSettingsListWidget
  -> subsystem of the configured class (owning local player)
  -> for each category: heading
       -> for each setting with a mapped widget class:
            CreateWidget -> BindSetting -> add to the category
```

## Lifecycle & Data Flow

### 1. Initialization

#### Building the list

`RebuildWidget` runs these steps:

1. Clears the entry array from any earlier build.
2. `ResolveSubsystem()` searches the owning local player, or the first local player of the world, for a subsystem whose class is **exactly** `ModularSettingsSubsystem`. Selecting an abstract or parent class finds nothing.
3. An empty scroll box is returned if no subsystem was found, as in the widget designer.
4. The owning controller is the subsystem's `GetCurrentPlayerController()`, or else the widget's `GetOwningPlayer()`. Without either, the scroll box stays empty.
5. Categories are read with `GetCategoriesInAlphabeticalOrder()`, and each gets a text heading.
6. For each setting of the category, the widget class is the first entry in `SettingWidgetClasses` whose key the setting `IsA`. Settings without a match are skipped. Their category heading still appears.
7. The entry is created for the owning controller, bound with `BindSetting`, and added to the list. A failed `CreateWidget` is skipped.
8. `ResolveNavigation()` links the entries.

If you map both a base class and one of its subclasses, the order of the map decides which one matches.

#### Binding an entry

`BindSetting(Setting)`:

1. Removes the subscriptions on the previously bound setting.
2. Stores a weak pointer to the new setting.
3. Subscribes the four hooks to the setting's delegates.
4. Calls `SettingBound` if the widget is already constructed.

`NativeConstruct` calls `SettingBound` when a setting is bound. In the list this gives the order `CreateWidget`, `BindSetting`, construction, `SettingBound`. `SettingBound` runs again each time the widget is constructed again.

The typed widgets store their reference before calling the base function, so `GetValueSetting()` and `GetSelectionSetting()` are valid inside `SettingBound`. Binding a setting of the wrong type fails a checked cast. A null setting is accepted, and `SettingBound` can then receive `nullptr`.

#### Self-binding entries

An entry placed by hand can set `BoundSettingClass` and `BoundSettingSubsystem`. If nothing is bound yet, `NativeConstruct` looks the setting up on the owning local player and passes it to `BindSetting`. The hooks and typed getters then work the same as for entries made by the list.

If the subsystem or the registered setting is not found, nothing is bound, `SettingBound` is not called, and no error is logged. The lookup is tried again the next time the widget is constructed.

<!-- TODO: verify the engine behavior of GetPlayerContext().GetLocalPlayer() for a self-binding entry that has no owning local player -->

### 2. Runtime Execution

#### Entry hooks

| Hook | Called when |
| :--- | :--- |
| `SettingBound` | A setting is ready to be displayed. Initialize your controls here. |
| `SettingUpdated` | The value was edited, reset, or restored from a save. |
| `SettingApplied` | The setting was applied. |
| `SettingEditableStateChanged` | The setting reports a new editability. The setting class must broadcast this. |
| `SettingPossibleValuesUpdated` | The options or range changed. The setting class must broadcast this; the built-in toggle description setters do. |

The widgets change and apply nothing on their own. Your entry calls `SetNewValue` and decides when to call `ApplySetting`.

#### Navigation

Up and Down move between entries in creation order and wrap between the first and last entry. The first and last entries also wrap with Previous and Next. Left and Right are stopped. `BuildNavigation()` is called on the first entry only.

<!-- TODO: verify that the navigation rules set on the other entries take effect without a BuildNavigation call on each -->

#### Combo box control

`ULimenComboBoxSettingEntry` is a `UWidget` modeled on the engine's string combo box, with `FSelectionSettingEntry` options.

| Area | Behavior |
| :--- | :--- |
| Options | `AddOption`, `RemoveOption`, `ClearOptions`, `FindOptionIndex`, `GetOptionAtIndex`, `GetOptionCount`. `AddOption` does not reject duplicates. |
| Selection | `SetSelectedOption`, `SetSelectedIndex`, `GetSelectedOption`, `GetSelectedIndex`, `ClearSelection`. Unknown ids and indexes are ignored. |
| Events | `OnSelectionChanged` with the entry and `ESelectInfo::Type`, and `OnOpening`. Both are Blueprint assignable. |
| Option widgets | Bind `OnGenerateEntryWidgetEvent` to return a custom widget. Otherwise a text block is created with the description as its tooltip. |
| Defaults | Padding `(4, 2)`, maximum list height `450`, down arrow shown, gamepad navigation mode on, focusable, default font at size 16 bold. |

A selection made from code also raises `OnSelectionChanged`, with `ESelectInfo::Direct`. Filter it out if you only want player input.

`ClearSelection()` also resets the stored selected id, including when it is called by `ClearOptions()` or by removing the selected option. Selecting the same id afterwards displays it again. The content widget is generated anew on every change.

The field notification for `SelectedOptionId` is raised before the new id is stored, both by `SetSelectedIndex` and by the Slate selection callback. In a field-change callback, use `GetSelectedOption()`.

<!-- BUG: ULimenComboBoxSettingEntry::SetSelectedIndex and HandleSelectionChanged broadcast the SelectedOptionId field change before assigning the new value -->
<!-- TODO: verify that DefaultOptions are not added twice, since both PostInitProperties and PostLoad add them -->

### 3. Teardown

An entry removes its subscriptions only when `BindSetting` is called again. They are `UObject` bindings, so they do not keep a destroyed entry alive. The list keeps only weak pointers to its entries. The combo box releases its Slate widgets in `ReleaseSlateResources`.

## Decoupling & Extension Points

* `SettingWidgetClasses` maps setting classes to entry widgets, so the list needs no knowledge of concrete settings. Abstract keys are allowed, for example `ULimenValueSetting`.
* `AreParamsValid`, `ResolveSubsystem`, and `ResolveNavigation` are virtual on the list.
* The entry hooks and `BindSetting` are virtual C++ functions. None of them is a Blueprint event, so an entry that reacts to setting changes needs a C++ base class. A Blueprint subclass can still provide the layout.
* The list's style properties set the alignment of entries and headings, and the color, font, justification, and margin of headings.

## Limitations & Edge Cases

* The list is built only in `RebuildWidget`. Settings registered afterwards do not appear until it is rebuilt.
* `AreParamsValid` checks only that the subsystem was resolved, not the widget class map.
* A heading font is not set by the constructor. Set `CategoryFont` on the list.
* `GetBoundSetting()` uses a checked cast and fails when nothing is bound.

## Related
* [Quick Start: Settings Widgets](limen-modular-settings-quickstart-settings-widgets.md)
* [Setting Types](limen-modular-settings-system-setting-types.md)
* [Settings Subsystem](limen-modular-settings-system-settings-subsystem.md)
* [Module Overview](limen-modular-settings-overview.md)
