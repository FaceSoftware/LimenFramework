// Copyright FaceSoftware. All rights reserved.


#include "UMG/LimenNumberPad.h"

#include "Widgets/SOverlay.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SGridPanel.h"
#include "Widgets/Text/STextBlock.h"


/** Resets the Slate code display to its empty placeholder. */
void ULimenNumberPad::ClearScreen()
{
	if (!Screen.IsValid()) return;
	FString CurrentText = TEXT("");
	for (int i = 0; i < MaxDigits; ++i)
	{
		CurrentText += TEXT("-");
	}
	Screen->SetText(FText::FromString(CurrentText));
}

/** Releases the keypad buttons, display, and their delegate bindings. */
void ULimenNumberPad::ReleaseSlateResources(const bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	for (const auto& Button : NumberButtons)
	{
		if (Button.IsValid())
		{
			Button->OnButtonClickedEvent.RemoveDynamic(this, &ThisClass::NumberPressed);
			Button->ReleaseSlateResources(bReleaseChildren);
		}
	}
	if (SubmitButton.IsValid())
	{
		SubmitButton->OnButtonClickedEvent.RemoveDynamic(this, &ThisClass::SubmitPressed);
		SubmitButton->ReleaseSlateResources(bReleaseChildren);
	}
	if (ClearButton.IsValid())
	{
		ClearButton->OnButtonClickedEvent.RemoveDynamic(this, &ThisClass::ClearPressed);
		ClearButton->ReleaseSlateResources(bReleaseChildren);
	}
	Screen.Reset();
	NumberButtons.Empty();
	SubmitButton.Reset();
	ClearButton.Reset();
}

/** Creates the keypad grid, display, and button controls. */
TSharedRef<SWidget> ULimenNumberPad::RebuildWidget()
{
	// return Super::RebuildWidget();

	
	TSharedRef<SGridPanel> GridPanel = SNew(SGridPanel);
	GridPanel->SetRowFill(0, 2.f);
	GridPanel->SetRowFill(1, 1.f);
	GridPanel->SetRowFill(2, 1.f);
	GridPanel->SetRowFill(3, 1.f);
	GridPanel->SetRowFill(4, 1.f);
	
	GridPanel->SetColumnFill(0, 1.f);
	GridPanel->SetColumnFill(1, 1.f);
	GridPanel->SetColumnFill(2, 1.f);

	{
		Screen = SNew(STextBlock);
		Screen->SetFont(ScreenFont);
		ClearScreen();

		auto ScreenOverlay = SNew(SOverlay)
			+SOverlay::Slot()
			.HAlign(HAlign_Fill)
			.VAlign(VAlign_Fill)
			[
				SNew(SImage).Image(&ScreenBrush)
			]
			+SOverlay::Slot()
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			[
				Screen.ToSharedRef()
			];

		auto ScreenSlot = GridPanel->AddSlot(0, 0);
		ScreenSlot.AttachWidget(ScreenOverlay);
		ScreenSlot.ColumnSpan(3);
		ScreenSlot.HAlign(HAlign_Fill);
		ScreenSlot.VAlign(VAlign_Fill);
	}

	// Numbers
	{
		{
			auto* ZeroButton = NewObject<ULimenButton>();
			ZeroButton->SetButtonText(FText::FromString(FString::Printf(TEXT("%d"), 0)));
			ZeroButton->SetButtonStyle(ButtonStyle);
			ZeroButton->SetButtonFont(ButtonFont);
			ZeroButton->OnButtonClickedEvent.AddUniqueDynamic(this, &ThisClass::NumberPressed);
			NumberButtons.Push(TStrongObjectPtr(ZeroButton));

			auto ZeroSlot = GridPanel->AddSlot(1, 4);
			ZeroSlot.AttachWidget(ZeroButton->TakeWidget());
			ZeroSlot.Padding(ButtonPadding);
		}

		{
			SubmitButton = TStrongObjectPtr(NewObject<ULimenButton>());
			SubmitButton->SetButtonText(SubmitButtonText);
			SubmitButton->SetButtonStyle(ButtonStyle);
			SubmitButton->SetButtonFont(ButtonFont);
			SubmitButton->OnButtonClickedEvent.AddUniqueDynamic(this, &ThisClass::SubmitPressed);

			auto SubmitButtonSlot = GridPanel->AddSlot(0, 4);
			SubmitButtonSlot.AttachWidget(SubmitButton->TakeWidget());
			SubmitButtonSlot.Padding(ButtonPadding);
		}

		{
			ClearButton = TStrongObjectPtr(NewObject<ULimenButton>());
			ClearButton->SetButtonText(ClearButtonText);
			ClearButton->SetButtonStyle(ButtonStyle);
			ClearButton->SetButtonFont(ButtonFont);
			ClearButton->OnButtonClickedEvent.AddUniqueDynamic(this, &ThisClass::ClearPressed);

			auto ClearButtonSlot = GridPanel->AddSlot(2, 4);
			ClearButtonSlot.AttachWidget(ClearButton->TakeWidget());
			ClearButtonSlot.Padding(ButtonPadding);
		}

		for (int y = 0; y < 3; ++y)
		{
			for (int x = 0; x < 3; ++x)
			{
				auto* Button = NewObject<ULimenButton>();
				const int32 ButtonNumber = y * 3 + x + 1;
				Button->SetButtonText(FText::FromString(FString::Printf(TEXT("%d"), ButtonNumber)));
				Button->SetButtonStyle(ButtonStyle);
				Button->SetButtonFont(ButtonFont);
				Button->OnButtonClickedEvent.AddUniqueDynamic(this, &ThisClass::NumberPressed);
				NumberButtons.Push(TStrongObjectPtr(Button));

				auto ButtonSlot = GridPanel->AddSlot(x, y + 1);
				ButtonSlot.AttachWidget(Button->TakeWidget());
				ButtonSlot.Padding(ButtonPadding);
			}
		}
	}

	return GridPanel;
}

/** Inserts a pressed digit into the first empty display position. */
void ULimenNumberPad::NumberPressed(ULimenButton* Button)
{
	if (!Screen.IsValid() || !IsValid(Button)) return;
	FString CurrentCode = Screen->GetText().ToString();

	int32 AvailableSlot = INDEX_NONE;
	if (!CurrentCode.FindChar(TEXT('-'), AvailableSlot))
	{
		return;
	}

	const FString ButtonText = Button->GetButtonText().ToString();
	if (ButtonText.Len() != 1 || ButtonText[0] < TEXT('0') || ButtonText[0] > TEXT('9')) return;
	CurrentCode[AvailableSlot] = ButtonText[0];

	Screen->SetText(FText::FromString(CurrentCode));
}

/** Clears the display when the clear button is pressed. */
void ULimenNumberPad::ClearPressed(ULimenButton* Button)
{
	ClearScreen();
}

/** Compares the entered code with the solution and broadcasts the result. */
void ULimenNumberPad::SubmitPressed(ULimenButton* Button)
{
	if (!Screen.IsValid()) return;
	OnCodeSubmitted.Broadcast(Screen->GetText().ToString() == Solution);
}
