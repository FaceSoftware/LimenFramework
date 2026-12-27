# ULimenTextLabel

 | |
 :--- | :--- |
 **Module** | `LimenWidgets` |
 **Header** | `#include "UMG/LimenTextLabel.h"` |
 **Inherits** | `UWidget` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenTextLabel` is a two-column Slate text widget with independently configured title and value text, fonts, colors, padding, and alignment. It is intended for simple textual key/value presentation inside a UMG widget tree. Its runtime setters update the corresponding stored property and live text block or layout slot when those Slate resources exist.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `LabelTitle` | `FText` | Not explicitly initialized here | `EditAnywhere, Category="Label"` | Title text. |
 `LabelTitleFont` | `FSlateFontInfo` | Not explicitly initialized here | `EditAnywhere, Category="Label"` | Title typeface and size. |
 `LabelTitlePadding` | `FMargin` | Not explicitly initialized here | `EditAnywhere, Category="Label"` | Title slot padding. |
 `LabelTitleTextColor` | `FSlateColor` | White | `EditAnywhere, Category="Label"` | Title color and opacity. |
 `LabelTitleVerticalAlignment` | `TEnumAsByte<EVerticalAlignment>` | Not explicitly initialized here | `EditAnywhere, Category="Label"` | Title slot vertical alignment. |
 `LabelTitleHorizontalAlignment` | `TEnumAsByte<EHorizontalAlignment>` | Not explicitly initialized here | `EditAnywhere, Category="Label"` | Title slot horizontal alignment. |
 `LabelValue` | `FText` | Not explicitly initialized here | `EditAnywhere, Category="Label"` | Value text. |
 `LabelValueFont` | `FSlateFontInfo` | Not explicitly initialized here | `EditAnywhere, Category="Label"` | Value typeface and size. |
 `LabelValuePadding` | `FMargin` | Not explicitly initialized here | `EditAnywhere, Category="Label"` | Value slot padding. |
 `LabelValueTextColor` | `FSlateColor` | White | `EditAnywhere, Category="Label"` | Value color and opacity. |
 `LabelValueVerticalAlignment` | `TEnumAsByte<EVerticalAlignment>` | Not explicitly initialized here | `EditAnywhere, Category="Label"` | Value slot vertical alignment. |
 `LabelValueHorizontalAlignment` | `TEnumAsByte<EHorizontalAlignment>` | Not explicitly initialized here | `EditAnywhere, Category="Label"` | Value slot horizontal alignment. |

## Functions

### `ULimenTextLabel`
```cpp
ULimenTextLabel();
```
* **Specifiers:** C++ constructor
* **Behavior:** Sets title and value colors to white; it does not explicitly initialize other custom properties.

### Text setter methods
```cpp
virtual void SetLabelTitle(const FText& InTitle);
virtual void SetLabelTitleFont(const FSlateFontInfo& InTitleFont);
virtual void SetLabelTitlePadding(const FMargin& InPadding);
virtual void SetLabelTitleTextColor(const FSlateColor& InColor);
virtual void SetLabelValue(const FText& InValue);
virtual void SetLabelValueFont(const FSlateFontInfo& InValueFont);
virtual void SetLabelValuePadding(const FMargin& InPadding);
virtual void SetLabelValueTextColor(const FSlateColor& InColor);
```
* **Specifiers:** Public C++ virtual methods; all eight are `UFUNCTION(BlueprintCallable)`.
* **Behavior:** Title/value text setters store the text, update their live `STextBlock` when valid, and invalidate cached volatility. Font setters store and apply their matching font to the corresponding block, then invalidate volatility. Color setters store and apply color to the corresponding block, then invalidate paint. Padding setters store their matching padding and update the corresponding horizontal-box slot when the root box exists.

### `ReleaseSlateResources`
```cpp
virtual void ReleaseSlateResources(bool bReleaseChildren) override;
```
* **Specifiers:** Public UMG lifecycle override
* **Behavior:** Calls the parent implementation and resets both Slate text-block pointers.

### `RebuildWidget`
```cpp
virtual TSharedRef<SWidget> RebuildWidget() override;
```
* **Specifiers:** Protected UMG override
* **Behavior:** Creates title and value `STextBlock`s from their text/font/color properties and adds them to a horizontal box with per-column padding and alignment.

## Lifecycle & Usage Notes

The widget rebuilds its Slate layout from the reflected properties. Text/font changes invalidate cached volatility and color changes invalidate paint; padding setters update an existing slot directly and do not explicitly invalidate layout in their implementations.

## Related
* [ULimenLabel](limen-widgets-api-ulimen-label.md)
* [Display Widgets](limen-widgets-system-display-widgets.md)
* [Quick Start: Display Widgets](limen-widgets-quickstart-display-widgets.md)