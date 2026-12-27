# Choice and Code Entry

## Prerequisites
- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:**
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[]
  {
      "Core", "CoreUObject", "Engine", "UMG", "Slate", "SlateCore", "LimenWidgets"
  });
  ```
- **Required Setup:**
  - A Widget Blueprint derived from `UMyChoiceWidget` that implements **Choice Data Received** and calls **Make Choice** from its option buttons.
  - A Widget Blueprint derived from `UMyKeypadWidget`, containing a `ULimenNumberPad` named `Keypad`. Set **Max Digits** to `4` and **Solution** to `1234`.

## Minimal C++ Integration

### 1. Include the Required Headers
```cpp
#include "Widgets/LimenChoiceWidget.h"
#include "UMG/LimenNumberPad.h"
```

### 2. Core Usage

```cpp
// MyChoiceWidget.h
#pragma once

#include "CoreMinimal.h"
#include "Widgets/LimenChoiceWidget.h"
#include "MyChoiceWidget.generated.h"

UCLASS()
class UMyChoiceWidget : public ULimenChoiceWidget
{
	GENERATED_BODY()

public:
	explicit UMyChoiceWidget(const FObjectInitializer& ObjectInitializer);
};
```

```cpp
// MyChoiceWidget.cpp
#include "MyChoiceWidget.h"

UMyChoiceWidget::UMyChoiceWidget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	SetWidgetLevel(20); // Above HUD and menus
}
```

```cpp
// MyKeypadWidget.h
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MyKeypadWidget.generated.h"

class ULimenNumberPad;
class UMyChoiceWidget;

UCLASS()
class UMyKeypadWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<ULimenNumberPad> Keypad;

	UPROPERTY(EditDefaultsOnly, Category="UI")
	TSubclassOf<UMyChoiceWidget> ChoiceClass;

	UPROPERTY(Transient)
	TObjectPtr<UMyChoiceWidget> ChoiceWidget;

	UFUNCTION()
	void HandleCodeSubmitted(bool bIsCodeCorrect);

	UFUNCTION()
	void HandleChoice(const FGameplayChoiceData& ChoiceData);
};
```

```cpp
// MyKeypadWidget.cpp
#include "MyKeypadWidget.h"

#include "MyChoiceWidget.h"
#include "UMG/LimenNumberPad.h"

void UMyKeypadWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	Keypad->OnCodeSubmitted.AddDynamic(this, &ThisClass::HandleCodeSubmitted);
}

void UMyKeypadWidget::HandleCodeSubmitted(const bool bIsCodeCorrect)
{
	if (!bIsCodeCorrect)
	{
		Keypad->ClearScreen();
		return;
	}

	if (!ChoiceClass || ChoiceWidget)
	{
		return;
	}

	FGameplayChoiceData Enter;
	Enter.Id = TEXT("Enter");
	Enter.DisplayName = NSLOCTEXT("Door", "Enter", "Go inside");

	FGameplayChoiceData Leave;
	Leave.Id = TEXT("Leave");
	Leave.DisplayName = NSLOCTEXT("Door", "Leave", "Walk away");

	FGameplayChoiceScreenData Screen;
	Screen.ChoicePrompt = NSLOCTEXT("Door", "Prompt", "The door is open.");
	Screen.Choices = { Enter, Leave };

	ChoiceWidget = CreateWidget<UMyChoiceWidget>(GetOwningPlayer(), ChoiceClass);
	ChoiceWidget->OnChoiceSelected.AddDynamic(this, &ThisClass::HandleChoice);
	ChoiceWidget->ShowWidget();
	ChoiceWidget->SetChoicesData(Screen);
}

void UMyKeypadWidget::HandleChoice(const FGameplayChoiceData& ChoiceData)
{
	UE_LOG(LogTemp, Log, TEXT("Chose %s"), *ChoiceData.Id.ToString());

	ChoiceWidget->HideAndRemoveFromParent();
	ChoiceWidget = nullptr;
}
```

## Verification

1. Show the keypad. The screen reads `----`.
2. Enter a wrong code and submit. The screen resets.
3. Enter `1234` and submit. The choice screen appears with two options.
4. Pick one. Its `Id` is logged and the choice screen is removed.

## Common Pitfalls

* **Nothing appears on the choice screen** if `ChoiceDataReceived` is not implemented in Blueprint.
* **The default Z-order is `0`**, so raise it as shown or the HUD covers the choices.
* **The keypad default accepts an empty code.** Always set `MaxDigits` and `Solution` to matching lengths.
* **The keypad does not clear itself** after Submit.
* **Set the input mode and cursor yourself** so the player can click the buttons.

## Next Steps
* [Architecture: Choice and Code Entry](limen-widgets-system-choice-and-code-entry.md)
* [`ULimenChoiceWidget` API Reference](limen-widgets-api-ulimen-choice-widget.md)
* [`ULimenNumberPad` API Reference](limen-widgets-api-ulimen-number-pad.md)
* [Widget Lifecycle](limen-widgets-quickstart-widget-lifecycle.md)
