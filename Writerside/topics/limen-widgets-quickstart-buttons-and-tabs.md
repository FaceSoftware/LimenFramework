# Buttons and Tabs

## Prerequisites
- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:**
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[]
  {
      "Core", "CoreUObject", "Engine", "UMG", "Slate", "SlateCore", "LimenWidgets"
  });
  ```
- **Required Setup:** A Widget Blueprint derived from the class below that contains:
  - a `ULimenButton` named `PlayButton`;
  - a `ULimenTabMenu` named `TabMenu`, with `ButtonStyle` and `ButtonSelectedStyle` configured on the tab button class.

## Minimal C++ Integration

### 1. Include the Required Headers
```cpp
// These Slate headers declare types that the public headers use.
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "UMG/Buttons/LimenButton.h"
#include "UMG/LimenTabMenu.h"
```

### 2. Core Usage

```cpp
// MyMainMenuWidget.h
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MyMainMenuWidget.generated.h"

class ULimenButton;
class ULimenTabMenu;

UCLASS()
class UMyMainMenuWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<ULimenButton> PlayButton;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<ULimenTabMenu> TabMenu;

	/** Button class for tabs added from code. */
	UPROPERTY(EditDefaultsOnly, Category="UI")
	TSubclassOf<ULimenButton> TabButtonClass;

	/** Content class for tabs added from code. */
	UPROPERTY(EditDefaultsOnly, Category="UI")
	TSubclassOf<UUserWidget> CreditsPageClass;

	UFUNCTION()
	void HandlePlayClicked(ULimenButton* Button);

	UFUNCTION()
	void HandleTabClicked(const FName& ButtonId);

	UFUNCTION()
	void HandleTabSelected(ULimenButton* Button);
};
```

```cpp
// MyMainMenuWidget.cpp
#include "MyMainMenuWidget.h"

#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "UMG/Buttons/LimenButton.h"
#include "UMG/LimenTabMenu.h"

void UMyMainMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	PlayButton->OnButtonClickedEvent.AddDynamic(this, &ThisClass::HandlePlayClicked);
	TabMenu->OnButtonClicked.AddDynamic(this, &ThisClass::HandleTabClicked);
	// Bound before Slate is built, so the initial selection is reported too.
	TabMenu->OnButtonSelected.AddDynamic(this, &ThisClass::HandleTabSelected);
}

void UMyMainMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// The Slate widgets exist here.
	PlayButton->SetButtonText(NSLOCTEXT("MainMenu", "Play", "Play"));

	const FName CreditsId(TEXT("Credits"));
	if (TabButtonClass && CreditsPageClass && !TabMenu->GetTabWidget(CreditsId))
	{
		FTabData Data;
		Data.Id = CreditsId;
		Data.TabTitle = NSLOCTEXT("MainMenu", "Credits", "Credits");
		Data.TabButtonClass = TabButtonClass;
		Data.TabMenuClass = CreditsPageClass;
		TabMenu->AddTab(Data);
	}
}

void UMyMainMenuWidget::HandlePlayClicked(ULimenButton* Button)
{
	UE_LOG(LogTemp, Log, TEXT("Clicked %s"), *Button->GetButtonId().ToString());
}

void UMyMainMenuWidget::HandleTabClicked(const FName& ButtonId)
{
	UE_LOG(LogTemp, Log, TEXT("Tab %s"), *ButtonId.ToString());
}

void UMyMainMenuWidget::HandleTabSelected(ULimenButton* Button)
{
	UE_LOG(LogTemp, Log, TEXT("Selected %s"), *Button->GetButtonText().ToString());
}
```

## Verification

1. Show the widget. `PlayButton` reads "Play", the tab row includes "Credits" after the tabs configured in the designer, and `Selected <Title>` is logged for the initially active tab.
2. Click `PlayButton`. Its `ButtonId` is logged.
3. Click an inactive tab. Its content appears, its button takes the selected style, and `Selected <Title>` and `Tab <Id>` are logged.

## Common Pitfalls

* **`GetButtonText()` asserts** before the button's Slate widget exists.
* **`SetButtonSelectedState` is ignored** before construction.
* **Selection delegates pass the button, not the tab `Id`.** Use `OnButtonClicked` when you need the `Id`.
* **A standalone button does not select itself on click.** Call `SetButtonSelectedState`.
* **`ClearTabs()` does not empty `Tabs`.** A Slate rebuild restores the tabs.
* **Give each tab a unique `Id`.** `GetTabWidget` returns the first match.
* **`NativeConstruct` can run more than once.** Guard `AddTab`, as the example does, to avoid duplicates.

## Next Steps
* [Architecture: Buttons and Tabs](limen-widgets-system-buttons-and-tabs.md)
* [`ULimenButton` API Reference](limen-widgets-api-ulimen-button.md)
* [`ULimenTabMenu` API Reference](limen-widgets-api-ulimen-tab-menu.md)
* [Slider](limen-widgets-quickstart-slider.md)
