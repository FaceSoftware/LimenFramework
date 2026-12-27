# Modal Dialogs

## Prerequisites
- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"LimenModals"` to your module's `.Build.cs`. The example also uses `UMG` controls:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[]
  {
      "Core", "CoreUObject", "Engine", "UMG", "Slate", "SlateCore",
      "LimenWidgets", "LimenModals"
  });
  ```
- **Required Setup:** A widget class for every modal kind you request. No Gameplay Tags or Data Assets are needed.

Replace `MYGAME_API` in the examples with your module's API macro.

## Minimal C++ Integration

### 1. Include the Required Headers
```cpp
#include "Subsystems/LimenModalsSubsystem.h"   // Subsystem and async actions
#include "UMG/LimenGenericModalWidget.h"       // Widget base and FModalParams
```

### 2. Create the Widget Base

The module has no ready-made modal. This C++ base shows the texts and answers on a button click. If you prefer to work only in Blueprint, skip to [Blueprint Usage](#blueprint-usage).

`MyModalWidget.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "UMG/LimenGenericModalWidget.h"
#include "MyModalWidget.generated.h"

class UButton;
class UTextBlock;

UCLASS(Abstract)
class MYGAME_API UMyModalWidget : public ULimenGenericModalWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual void ModalParamsUpdated(const FModalParams& InModalParams) override;

	/** Sends the response. ModalDismissed also hides the widget. */
	virtual void Respond(const bool bAccepted);

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TitleText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ContentText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> AcceptButton;

	/** Optional, so a confirmation dialog can have a single button. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> DeclineButton;

private:
	UFUNCTION()
	void HandleAcceptClicked();

	UFUNCTION()
	void HandleDeclineClicked();
};
```

`MyModalWidget.cpp`:

```cpp
#include "MyModalWidget.h"

#include "Components/Button.h"
#include "Components/TextBlock.h"

void UMyModalWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	AcceptButton->OnClicked.AddDynamic(this, &ThisClass::HandleAcceptClicked);
	if (DeclineButton)
	{
		DeclineButton->OnClicked.AddDynamic(this, &ThisClass::HandleDeclineClicked);
	}
}

void UMyModalWidget::ModalParamsUpdated(const FModalParams& InModalParams)
{
	TitleText->SetText(InModalParams.Title);
	ContentText->SetText(InModalParams.Content);
}

void UMyModalWidget::Respond(const bool bAccepted)
{
	ModalDismissed(bAccepted);
}

void UMyModalWidget::HandleAcceptClicked()
{
	Respond(true);
}

void UMyModalWidget::HandleDeclineClicked()
{
	Respond(false);
}
```

### 3. Create and Register the Widget Blueprints

1. Create a Widget Blueprint whose parent is `UMyModalWidget`.
2. Add widgets named `TitleText`, `ContentText`, `AcceptButton` and, if wanted, `DeclineButton`.
3. In **Project Settings**, find the Limen modals settings (section name `Limen - Modals System`) and assign your Blueprints to **Confirmation Modal Class**, **Consent Modal Class** and **Timed Modal Class**.

The settings use the `Limen` config file. To set them as shared project defaults, add them to `Config/DefaultLimen.ini`, adjusting the asset paths:

```ini
[/Script/LimenModals.LimenModalsDeveloperSettings]
ConfirmationModalClass=/Game/UI/Modals/WBP_ConfirmationModal.WBP_ConfirmationModal_C
ConsentModalClass=/Game/UI/Modals/WBP_ConsentModal.WBP_ConsentModal_C
TimedModalClass=/Game/UI/Modals/WBP_TimedModal.WBP_TimedModal_C
```

<!-- TODO: verify where Project Settings edits are saved; the class declares Config="Limen" without DefaultConfig -->

### 4. Core Usage

`MyPlayerController.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "MyPlayerController.generated.h"

class ULimenGenericModalWidget;

UCLASS()
class MYGAME_API AMyPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "UI")
	void AskToQuit();

private:
	void HandleQuitResponse(ULimenGenericModalWidget* ModalWidget, bool bAccepted);
};
```

`MyPlayerController.cpp`:

```cpp
#include "MyPlayerController.h"

#include "Engine/GameInstance.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Subsystems/LimenModalsSubsystem.h"

#define LOCTEXT_NAMESPACE "MyPlayerController"

void AMyPlayerController::AskToQuit()
{
	if (!IsLocalController()) return;

	UGameInstance* GameInstance = GetGameInstance();
	ULimenModalsSubsystem* Modals = GameInstance ? GameInstance->GetSubsystem<ULimenModalsSubsystem>() : nullptr;
	if (!Modals) return;

	const FModalParams Params(
		LOCTEXT("QuitTitle", "Quit game"),
		LOCTEXT("QuitContent", "Unsaved progress will be lost. Quit anyway?"));

	ULimenGenericModalWidget* Modal = Modals->DisplayConsentModal(Params);
	if (!Modal)
	{
		UE_LOG(LogTemp, Warning, TEXT("Consent modal not shown. Check ConsentModalClass."));
		return;
	}

	Modal->OnModalResponseReceived.AddUObject(this, &ThisClass::HandleQuitResponse);

	bShowMouseCursor = true;
	SetInputMode(FInputModeUIOnly());
}

void AMyPlayerController::HandleQuitResponse(ULimenGenericModalWidget* ModalWidget, bool bAccepted)
{
	bShowMouseCursor = false;
	SetInputMode(FInputModeGameOnly());

	if (bAccepted)
	{
		UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
	}
}

#undef LOCTEXT_NAMESPACE
```

`DisplayConfirmationModal` and `DisplayTimedModal` are used the same way.

## Blueprint Usage {id="blueprint-usage"}

### Widget Without C++

1. Create a Widget Blueprint whose parent is `LimenGenericModalWidget`, and add your text and button controls.
2. Implement the **Modal Params Updated** event and copy `Title` and `Content` into your text controls.
3. From each button's click event, call **Modal Dismissed** and set `Accepted`. This broadcasts the response and hides the widget.
4. Assign the Blueprint in **Project Settings**, as in step 3 above.

### Showing a Modal

Blueprint graphs can use these nodes from the `Limen|Modals` category.

 Node | Input | `On Modal Dismissed` outputs |
 :--- | :--- | :--- |
 **Display Confirmation Modal** | `Params` | `Modal Widget` |
 **Display Consent Modal** | `Params` | `Modal Widget`, `Accepted` |

Create `Params` with a **Make ModalParams** node and place your response logic on the **On Modal Dismissed** pin, not on the immediate execution pin. **On Modal Dismissed** never fires if the modal cannot be shown. There is no timed modal node.

## Adding a Timeout for Timed Modals

`DisplayTimedModal` does not start a timer. Implement the timeout in the widget you assign to `TimedModalClass`. Cancel the timer when the user answers: dismissal hides the widget, and a timer left running would send a second response.

`MyTimedModalWidget.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "MyModalWidget.h"
#include "MyTimedModalWidget.generated.h"

UCLASS(Abstract)
class MYGAME_API UMyTimedModalWidget : public UMyModalWidget
{
	GENERATED_BODY()

protected:
	virtual void ModalParamsUpdated(const FModalParams& InModalParams) override;
	virtual void Respond(const bool bAccepted) override;
	virtual void NativeDestruct() override;

private:
	void HandleTimeout();
	void ClearTimeout();

	FTimerHandle TimeoutHandle;
};
```

`MyTimedModalWidget.cpp`:

```cpp
#include "MyTimedModalWidget.h"

#include "Engine/World.h"
#include "TimerManager.h"

void UMyTimedModalWidget::ModalParamsUpdated(const FModalParams& InModalParams)
{
	Super::ModalParamsUpdated(InModalParams);

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(TimeoutHandle, this, &ThisClass::HandleTimeout, 10.0f, false);
	}
}

void UMyTimedModalWidget::Respond(const bool bAccepted)
{
	ClearTimeout();
	Super::Respond(bAccepted);
}

void UMyTimedModalWidget::NativeDestruct()
{
	ClearTimeout();
	Super::NativeDestruct();
}

void UMyTimedModalWidget::HandleTimeout()
{
	Respond(false);
}

void UMyTimedModalWidget::ClearTimeout()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(TimeoutHandle);
	}
}
```

This world timer does not advance while the game is paused.

## Verification

1. Call `AskToQuit()` in Play In Editor. The consent widget appears with the two texts.
2. Click **Decline**. The widget is hidden and input returns to the game.
3. Call it again and click **Accept**. The session ends.
4. Optionally run the `Limen.Modals` tests from the Automation window. They check parameter delivery, responses and invalid async contexts, but not your widget or settings.

## Common Pitfalls

* **`nullptr` returned:** the matching class setting is empty, fails to load or is abstract, there is no valid game world, or the process is a dedicated server. The module logs nothing.
* **Hidden is not necessarily destroyed:** `ModalDismissed` calls `HideWidget()`. Do not rely on `NativeDestruct` running at that moment.
* **Response never received:** the widget answered before you subscribed, such as from inside an update hook.
* **Blueprint flow never continues:** the async node failed to show the modal, or the widget was closed without calling `ModalDismissed`.
* **Buttons cannot be clicked:** the module does not change the input mode or cursor.
* **Placeholder text `ModalTitle` / `ModalContent`:** the request used default-constructed `FModalParams`.

<!-- TODO: verify whether ULimenWidget::HideWidget also removes the widget from the viewport; LimenWidgets is outside this module -->

## Next Steps
* [Architecture: Modal Dialogs](limen-modals-system-modal-dialogs.md)
* [`ULimenModalsSubsystem` API Reference](limen-modals-api-ulimen-modals-subsystem.md)
* [Module Overview](limen-modals-overview.md)
