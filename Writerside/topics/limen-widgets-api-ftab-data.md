# FTabData

 | |
 :--- | :--- |
 **Module** | `LimenWidgets` |
 **Header** | `#include "UMG/LimenTabMenu.h"` |
 **Inherits** | None |
 **Reflection** | `USTRUCT(BlueprintType)` |

## Purpose & Role

`FTabData` describes the two classes and identifier needed to build one `ULimenTabMenu` entry. It supplies the tab button label and button subclass, the content widget class to instantiate, and an ID later used to look up that content.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `Id` | `FName` | Not explicitly initialized here | `EditAnywhere, BlueprintReadWrite` | Tab key stored with the created button/content pair. |
 `TabTitle` | `FText` | Not explicitly initialized here | `EditAnywhere, BlueprintReadWrite` | Text assigned to the button instance. |
 `TabButtonClass` | `TSubclassOf<ULimenButton>` | Not explicitly initialized here | `EditAnywhere, BlueprintReadWrite` | Button subclass to construct. If unset, `AddTab_Internal` returns null without creating the entry. |
 `TabMenuClass` | `TSubclassOf<UWidget>` | Not explicitly initialized here | `EditAnywhere, BlueprintReadWrite` | Content widget class to create. If unset, the button is created with no corresponding content widget. |

## Functions

This struct declares no custom functions.

## Lifecycle & Usage Notes

Pass the struct to `ULimenTabMenu::AddTab` or add it to the menu's editable `Tabs` array. The implementation uses `Id` for lookup and `TabTitle` for the label; it does not check for duplicate IDs.

## Related
* [ULimenTabMenu](limen-widgets-api-ulimen-tab-menu.md)
* [Buttons and Tabs](limen-widgets-system-buttons-and-tabs.md)