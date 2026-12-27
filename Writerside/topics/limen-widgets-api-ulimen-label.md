# ULimenLabel

 | |
 :--- | :--- |
 **Module** | `LimenWidgets` |
 **Header** | `#include "UMG/LimenTextLabel.h"` |
 **Inherits** | `UWidget` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenLabel` is a title-and-widget layout variant of `ULimenTextLabel`: the left side is a title and the right side is a user widget chosen by class or assigned at runtime. It keeps the value widget strongly referenced and supports changing the title and value widget after Slate construction; the typed Blueprint getter filters the stored instance by the requested class.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `LabelTitle` | `FText` | Not explicitly initialized here | `EditAnywhere, Category="Label"` | Title displayed in the first column. |
 `LabelTitleFont` | `FSlateFontInfo` | Not explicitly initialized here | `EditAnywhere, Category="Label"` | Title font. |
 `LabelTitlePadding` | `FMargin` | Not explicitly initialized here | `EditAnywhere, Category="Label"` | Title column padding. |
 `LabelTitleVerticalAlignment` | `TEnumAsByte<EVerticalAlignment>` | Not explicitly initialized here | `EditAnywhere, Category="Label"` | Title column vertical alignment. |
 `LabelTitleHorizontalAlignment` | `TEnumAsByte<EHorizontalAlignment>` | Not explicitly initialized here | `EditAnywhere, Category="Label"` | Horizontal alignment of the title slot. |
 `LabelValue` | `TSubclassOf<UUserWidget>` | Not explicitly initialized here | `EditAnywhere, Category="Label"` | Class used to create the value widget during Slate rebuild. |
 `LabelValuePadding` | `FMargin` | Not explicitly initialized here | `EditAnywhere, Category="Label"` | Padding around the value widget. |
 `LabelValueVerticalAlignment` | `TEnumAsByte<EVerticalAlignment>` | Not explicitly initialized here | `EditAnywhere, Category="Label"` | Value widget vertical alignment. |
 `LabelValueHorizontalAlignment` | `TEnumAsByte<EHorizontalAlignment>` | Not explicitly initialized here | `EditAnywhere, Category="Label"` | Value widget horizontal alignment. |

## Functions

### `ULimenLabel`
```cpp
ULimenLabel();
```
* **Specifiers:** C++ constructor
* **Behavior:** Empty constructor body.

### Title setters
```cpp
void SetLabelTitle(const FText& InTitle);
void SetLabelTitleFont(const FSlateFontInfo& InTitleFont);
void SetLabelTitlePadding(const FMargin& InPadding);
```
* **Specifiers:** Public C++ only
* **Behavior:** Each setter stores its argument and updates the live title text block or its slot when Slate is built. The text/font setters do nothing to a Slate object before construction; the padding setter is applied on the next rebuild if there is no live root box.

### `SetLabelValue`
```cpp
void SetLabelValue(UUserWidget* InWidget);
```
* **Specifiers:** Public C++ only
* **Parameters:** Widget to store as the value; null is accepted by the strong pointer assignment.
* **Behavior:** Stores the object in a `TStrongObjectPtr`; if the root box exists, attaches the new widget Slate representation to the value slot, or attaches an `SSpacer` for null. Then calls `InvalidateLayoutAndVolatility`.

### `GetLabelValue`
```cpp
UUserWidget* GetLabelValue() const;
UUserWidget* GetLabelValue(TSubclassOf<UUserWidget> Class) const;
template<typename T> T* GetLabelValue() const;
```
* **Specifiers:** The `TSubclassOf` overload is `UFUNCTION(BlueprintCallable, meta=(DeterminesOutputType="Class"))`; the other overloads are C++ only.
* **Parameters:** `Class` or template type requests a user-widget type.
* **Returns:** The no-argument overload returns the strong instance or null. The `TSubclassOf` overload returns the instance only when it is of the requested class (or the class is unset); otherwise it returns null. The C++ template statically requires `T` to derive from `UUserWidget` and returns `Cast<T>(GetLabelValue())`.

### `ReleaseSlateResources`
```cpp
virtual void ReleaseSlateResources(bool bReleaseChildren) override;
```
* **Specifiers:** Public UMG lifecycle override
* **Behavior:** Calls the parent and resets the title text block. It does not reset `LabelValueWidget`.

### `RebuildWidget`
```cpp
virtual TSharedRef<SWidget> RebuildWidget() override;
```
* **Specifiers:** Protected UMG override
* **Behavior:** In design time, discards a retained instance if its class differs from the selected value class. If a class is configured and no instance is retained, creates the user widget with this widget as context and stores it strongly. Builds the title text block, then returns a horizontal box containing the title and either the value widget's Slate representation or a spacer. Each slot uses its corresponding title/value padding and alignment properties.

## Lifecycle & Usage Notes

Assign `LabelValue` before Slate rebuild to have the class instantiated automatically, or use `SetLabelValue` to replace the live value slot. The returned value widget is held strongly. `ReleaseSlateResources` resets Slate pointers but retains the value widget UObject for a later rebuild.

## Related
* [ULimenTextLabel](limen-widgets-api-ulimen-text-label.md)
* [Display Widgets](limen-widgets-system-display-widgets.md)
* [Quick Start: Display Widgets](limen-widgets-quickstart-display-widgets.md)