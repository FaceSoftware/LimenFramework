// Copyright FaceSoftware. All rights reserved.


#include "UMG/LimenComboBoxSettingEntry.h"

#include "Widgets/SNullWidget.h"
#include "UObject/EditorObjectVersion.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/Font.h"
#include "Settings/LimenSelectionSetting.h"
#include "Styling/DefaultStyleCache.h"
#include "Styling/UMGCoreStyle.h"


/** @brief Initializes combo-box styling and default Slate behavior. */
ULimenComboBoxSettingEntry::ULimenComboBoxSettingEntry(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
PRAGMA_DISABLE_DEPRECATION_WARNINGS
	WidgetStyle = UE::Slate::Private::FDefaultStyleCache::GetRuntime().GetComboBoxStyle();
	ItemStyle = UE::Slate::Private::FDefaultStyleCache::GetRuntime().GetTableRowStyle();
	ScrollBarStyle = UE::Slate::Private::FDefaultStyleCache::GetRuntime().GetScrollBarStyle();

#if WITH_EDITOR 
	if (IsEditorWidget())
	{
		WidgetStyle = UE::Slate::Private::FDefaultStyleCache::GetEditor().GetComboBoxStyle();
		ItemStyle = UE::Slate::Private::FDefaultStyleCache::GetEditor().GetTableRowStyle();
		ScrollBarStyle = UE::Slate::Private::FDefaultStyleCache::GetEditor().GetScrollBarStyle();
	}
#endif
	
	ForegroundColor = ItemStyle.TextColor;
	bIsFocusable = true;

	ContentPadding = FMargin(4.0, 2.0);
	MaxListHeight = 450.0f;
	HasDownArrow = true;
	EnableGamepadNavigationMode = true;
	// We don't want to try and load fonts on the server.
	if ( !IsRunningDedicatedServer() )
	{
		static ConstructorHelpers::FObjectFinder<UFont> RobotoFontObj(*UWidget::GetDefaultFontName());
		Font = FSlateFontInfo(RobotoFontObj.Object, 16, FName("Bold"));
	}
PRAGMA_ENABLE_DEPRECATION_WARNINGS
}

/** @brief Adds the configured default options after object initialization. */
void ULimenComboBoxSettingEntry::PostInitProperties()
{
	Super::PostInitProperties();

	// Initialize the set of options from the default set only once.
	for (const FSelectionSettingEntry& DefaultOption : DefaultOptions)
	{
		AddOption(DefaultOption);
	}
}

/** @brief Releases the Slate combo box and its content widget. */
void ULimenComboBoxSettingEntry::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);

	MyComboBox.Reset();
	ComboBoxContent.Reset();
}

/** @brief Serializes this widget with the editor object custom version. */
void ULimenComboBoxSettingEntry::Serialize(FArchive& Ar)
{
	Super::Serialize(Ar);

	Ar.UsingCustomVersion(FEditorObjectVersion::GUID);
}

/** @brief Restores default options and migrates legacy gamepad navigation state. */
void ULimenComboBoxSettingEntry::PostLoad()
{
	Super::PostLoad();

	// Initialize the set of options from the default set only once.
	for (const FSelectionSettingEntry& DefaultOption : DefaultOptions)
	{
		AddOption(DefaultOption);
	}

	if (GetLinkerCustomVersion(FEditorObjectVersion::GUID) < FEditorObjectVersion::ComboBoxControllerSupportUpdate)
	{
PRAGMA_DISABLE_DEPRECATION_WARNINGS
		EnableGamepadNavigationMode = false;
PRAGMA_ENABLE_DEPRECATION_WARNINGS
	}
}

/** @brief Constructs and returns the Slate combo-box widget. */
TSharedRef<SWidget> ULimenComboBoxSettingEntry::RebuildWidget()
{
	const int32 InitialIndex = FindOptionIndex(SelectedOptionId);
	if ( InitialIndex != -1 )
	{
		CurrentOptionPtr = Options[InitialIndex];
	}
PRAGMA_DISABLE_DEPRECATION_WARNINGS
	MyComboBox =
		SNew(SComboBox< TSharedPtr<FSelectionSettingEntry> >)
		.ComboBoxStyle(&WidgetStyle)
		.ItemStyle(&ItemStyle)
		.ForegroundColor(ForegroundColor)
		.OptionsSource(&Options)
		.InitiallySelectedItem(CurrentOptionPtr)
		.ContentPadding(ContentPadding)
		.MaxListHeight(MaxListHeight)
		.HasDownArrow(HasDownArrow)
		.EnableGamepadNavigationMode(EnableGamepadNavigationMode)
		.OnGenerateWidget(BIND_UOBJECT_DELEGATE(SComboBox< TSharedPtr<FSelectionSettingEntry> >::FOnGenerateWidget, HandleGenerateWidget))
		.OnSelectionChanged(BIND_UOBJECT_DELEGATE(SComboBox< TSharedPtr<FSelectionSettingEntry> >::FOnSelectionChanged, HandleSelectionChanged))
		.OnComboBoxOpening(BIND_UOBJECT_DELEGATE(FOnComboBoxOpening, HandleOpening))
	    .ScrollBarStyle(&ScrollBarStyle)
		.IsFocusable(bIsFocusable)
		[
			SAssignNew(ComboBoxContent, SBox)
		];
PRAGMA_ENABLE_DEPRECATION_WARNINGS
	if ( InitialIndex != -1 )
	{
		// Generate the widget for the initially selected widget if needed
		UpdateOrGenerateWidget(CurrentOptionPtr);
	}

	return MyComboBox.ToSharedRef();
}

/** @brief Adds an option and refreshes the Slate list. */
void ULimenComboBoxSettingEntry::AddOption(const FSelectionSettingEntry& Option)
{
	Options.Add(MakeShareable(new FSelectionSettingEntry(Option)));

	RefreshOptions();
}

/** @brief Removes an option by identifier, clearing it first if selected. */
bool ULimenComboBoxSettingEntry::RemoveOption(const FName& Option)
{
	const int32 OptionIndex = FindOptionIndex(Option);

	if ( OptionIndex != -1 )
	{
		if ( Options[OptionIndex] == CurrentOptionPtr )
		{
			ClearSelection();
		}

		Options.RemoveAt(OptionIndex);

		RefreshOptions();

		return true;
	}

	return false;
}

/** @brief Returns the index of an option identifier, or -1 if absent. */
int32 ULimenComboBoxSettingEntry::FindOptionIndex(const FName& Option) const
{
	for ( int32 OptionIndex = 0; OptionIndex < Options.Num(); OptionIndex++ )
	{
		const TSharedPtr<FSelectionSettingEntry>& OptionAtIndex = Options[OptionIndex];

		if ( ( *OptionAtIndex ) == Option )
		{
			return OptionIndex;
		}
	}

	return -1;
}

/** @brief Returns the option at an index, or an empty entry if out of range. */
FSelectionSettingEntry ULimenComboBoxSettingEntry::GetOptionAtIndex(int32 Index) const
{
	if (Index >= 0 && Index < Options.Num())
	{
		return *(Options[Index]);
	}
	return FSelectionSettingEntry();
}

/** @brief Clears all options and the current selection. */
void ULimenComboBoxSettingEntry::ClearOptions()
{
	ClearSelection();

	Options.Empty();

	if ( MyComboBox.IsValid() )
	{
		MyComboBox->RefreshOptions();
	}
}

/** @brief Clears the current option and displayed combo-box content. */
void ULimenComboBoxSettingEntry::ClearSelection()
{
	CurrentOptionPtr.Reset();

	if ( MyComboBox.IsValid() )
	{
		MyComboBox->ClearSelection();
	}

	if ( ComboBoxContent.IsValid() )
	{
		ComboBoxContent->SetContent(SNullWidget::NullWidget);
	}
}

/** @brief Refreshes the Slate list from the current options array. */
void ULimenComboBoxSettingEntry::RefreshOptions()
{
	if ( MyComboBox.IsValid() )
	{
		MyComboBox->RefreshOptions();
	}
}

/** @brief Selects an option by identifier when it exists. */
void ULimenComboBoxSettingEntry::SetSelectedOption(const FName& OptionId)
{
	const int32 InitialIndex = FindOptionIndex(OptionId);
	SetSelectedIndex(InitialIndex);
}

/** @brief Selects the option at the given valid index. */
void ULimenComboBoxSettingEntry::SetSelectedIndex(const int32 Index)
{
	if (Options.IsValidIndex(Index))
	{
		CurrentOptionPtr = Options[Index];
		// Don't select item if its already selected
		if (SelectedOptionId != CurrentOptionPtr->Id)
		{
			BroadcastFieldValueChanged(FFieldNotificationClassDescriptor::SelectedOptionId);
			SelectedOptionId = CurrentOptionPtr->Id;

			if (ComboBoxContent.IsValid())
			{
				MyComboBox->SetSelectedItem(CurrentOptionPtr);
				UpdateOrGenerateWidget(CurrentOptionPtr);
			}		
			else
			{
				HandleSelectionChanged(CurrentOptionPtr, ESelectInfo::Direct);
			}
		}
	}
}
/** @brief Returns the currently selected option, or an empty entry. */
FSelectionSettingEntry ULimenComboBoxSettingEntry::GetSelectedOption() const
{
	if (CurrentOptionPtr.IsValid())
	{
		return *CurrentOptionPtr;
	}
	return FSelectionSettingEntry();
}

/** @brief Returns the selected option's index, or -1 when none is selected. */
int32 ULimenComboBoxSettingEntry::GetSelectedIndex() const
{
	if (CurrentOptionPtr.IsValid())
	{
		for (int32 OptionIndex = 0; OptionIndex < Options.Num(); ++OptionIndex)
		{
			if (Options[OptionIndex] == CurrentOptionPtr)
			{
				return OptionIndex;
			}
		}
	}

	return -1;
}

/** @brief Returns the number of available options. */
int32 ULimenComboBoxSettingEntry::GetOptionCount() const
{
	return Options.Num();
}

/** @brief Returns whether the combo-box menu is open. */
bool ULimenComboBoxSettingEntry::IsOpen() const
{
	return MyComboBox.IsValid() && MyComboBox->IsOpen();
}

PRAGMA_DISABLE_DEPRECATION_WARNINGS
/** @brief Sets the combo-box button content padding. */
void  ULimenComboBoxSettingEntry::SetContentPadding(FMargin InPadding)
{
	ContentPadding = InPadding;
	if (MyComboBox.IsValid())
	{
		MyComboBox->SetButtonContentPadding(InPadding);
	}
}

/** @brief Returns the combo-box button content padding. */
FMargin  ULimenComboBoxSettingEntry::GetContentPadding() const
{
	return ContentPadding;
}

/** @brief Enables or disables gamepad navigation mode. */
void ULimenComboBoxSettingEntry::SetEnableGamepadNavigationMode(bool InEnableGamepadNavigationMode)
{
	EnableGamepadNavigationMode = InEnableGamepadNavigationMode;
	if (MyComboBox.IsValid())
	{
		MyComboBox->SetEnableGamepadNavigationMode(EnableGamepadNavigationMode);
	}
}

/** @brief Returns whether gamepad navigation mode is enabled. */
bool ULimenComboBoxSettingEntry::IsEnableGamepadNavigationMode() const
{
	return EnableGamepadNavigationMode;
}

/** @brief Returns whether the combo box displays its down arrow. */
bool ULimenComboBoxSettingEntry::IsHasDownArrow() const
{
	return HasDownArrow;
}

/** @brief Shows or hides the combo-box down arrow. */
void ULimenComboBoxSettingEntry::SetHasDownArrow(bool InHasDownArrow)
{
	HasDownArrow = InHasDownArrow;
	if (MyComboBox.IsValid())
	{
		MyComboBox->SetHasDownArrow(HasDownArrow);
	}
}

/** @brief Returns the maximum height of the option list. */
float ULimenComboBoxSettingEntry::GetMaxListHeight() const
{
	return MaxListHeight;
}

/** @brief Sets the maximum height of the option list. */
void ULimenComboBoxSettingEntry::SetMaxListHeight(float InMaxHeight)
{
	MaxListHeight = InMaxHeight;
	if (MyComboBox.IsValid())
	{
		MyComboBox->SetMaxHeight(MaxListHeight);
	}
}

/** @brief Returns the font used for generated option labels. */
const FSlateFontInfo&  ULimenComboBoxSettingEntry::GetFont() const
{
	return Font;
}

/** @brief Returns the combo-box widget style. */
const FComboBoxStyle& ULimenComboBoxSettingEntry::GetWidgetStyle() const
{
	return WidgetStyle;
}

/** @brief Returns the option row style. */
const FTableRowStyle& ULimenComboBoxSettingEntry::GetItemStyle() const
{
	return ItemStyle;
}

/** @brief Returns the option-list scroll bar style. */
const FScrollBarStyle& ULimenComboBoxSettingEntry::GetScrollBarStyle() const
{
	return ScrollBarStyle;
}

/** @brief Returns whether the combo box can receive keyboard focus. */
bool ULimenComboBoxSettingEntry::IsFocusable() const
{
	return bIsFocusable;
}

/** @brief Returns the foreground color used by the combo box. */
FSlateColor ULimenComboBoxSettingEntry::GetForegroundColor() const
{
	return ForegroundColor;
}

/** @brief Sets the combo-box style and invalidates the current Slate style. */
void ULimenComboBoxSettingEntry::SetWidgetStyle(const FComboBoxStyle& InWidgetStyle)
{
	WidgetStyle = InWidgetStyle;
	if (MyComboBox.IsValid())
	{
		MyComboBox->InvalidateStyle();
	}
}

/** @brief Sets the option row style and invalidates existing row styling. */
void ULimenComboBoxSettingEntry::SetItemStyle(const FTableRowStyle& InItemStyle)
{
	ItemStyle = InItemStyle;
	if (MyComboBox.IsValid())
	{
		MyComboBox->InvalidateItemStyle();
	}
}

/** @brief Sets the scroll bar style before the Slate widget is created. */
void ULimenComboBoxSettingEntry::InitScrollBarStyle(const FScrollBarStyle& InScrollBarStyle)
{
	ensureMsgf(!MyComboBox.IsValid(), TEXT("The widget is already created."));
	ScrollBarStyle = InScrollBarStyle;
}

/** @brief Sets the option label font before the Slate widget is created. */
void ULimenComboBoxSettingEntry::InitFont(const FSlateFontInfo& InFont)
{
	ensureMsgf(!MyComboBox.IsValid(), TEXT("The widget is already created."));
	Font = InFont;
}

/** @brief Sets keyboard focus behavior before the Slate widget is created. */
void ULimenComboBoxSettingEntry::InitIsFocusable(const bool InIsFocusable)
{
	ensureMsgf(!MyComboBox.IsValid(), TEXT("The widget is already created."));
	bIsFocusable = InIsFocusable;
}

/** @brief Sets the foreground color before the Slate widget is created. */
void ULimenComboBoxSettingEntry::InitForegroundColor(const FSlateColor& InForegroundColor)
{
	ensureMsgf(!MyComboBox.IsValid(), TEXT("The widget is already created."));
	ForegroundColor = InForegroundColor;
}

PRAGMA_ENABLE_DEPRECATION_WARNINGS

/** @brief Updates the displayed option text or generates its content widget. */
void ULimenComboBoxSettingEntry::UpdateOrGenerateWidget(TSharedPtr<FSelectionSettingEntry> Item)
{
	// If no custom widget was supplied and the default STextBlock already exists,
	// just update its text instead of rebuilding the widget.
	if (DefaultComboBoxContent.IsValid() && (IsDesignTime() || OnGenerateEntryWidgetEvent.IsBound()))
	{
		const FSelectionSettingEntry Entry = Item.IsValid() ? *Item : FSelectionSettingEntry();
		DefaultComboBoxContent.Pin()->SetText(Entry.DisplayText());
	}
	else if (ComboBoxContent.IsValid())
	{
		DefaultComboBoxContent.Reset();
		ComboBoxContent->SetContent(HandleGenerateWidget(Item));
	}
}

/** @brief Generates custom option content or the default text row. */
TSharedRef<SWidget> ULimenComboBoxSettingEntry::HandleGenerateWidget(TSharedPtr<FSelectionSettingEntry> Item) const
{
	const FSelectionSettingEntry Entry = Item.IsValid() ? *Item : FSelectionSettingEntry();

	// Call the user's delegate to see if they want to generate a custom widget bound to the data source.
	if ( !IsDesignTime() && OnGenerateEntryWidgetEvent.IsBound() )
	{
		UWidget* Widget = OnGenerateEntryWidgetEvent.Execute(Entry);
		if ( Widget != nullptr)
		{
			return Widget->TakeWidget();
		}
	}

	// If a row wasn't generated, just create the default one, a simple text block of the item's name.
PRAGMA_DISABLE_DEPRECATION_WARNINGS
	return SNew(STextBlock)
		.Text(Entry.DisplayText())
		.Font(Font)
		.ToolTipText(Entry.SettingEntryDescriptionText);
PRAGMA_ENABLE_DEPRECATION_WARNINGS
}

/** @brief Updates selection state and broadcasts the selection change. */
void ULimenComboBoxSettingEntry::HandleSelectionChanged(TSharedPtr<FSelectionSettingEntry> Item, ESelectInfo::Type SelectionType)
{
	CurrentOptionPtr = Item;
	BroadcastFieldValueChanged(FFieldNotificationClassDescriptor::SelectedOptionId);
	SelectedOptionId = CurrentOptionPtr.IsValid() ? CurrentOptionPtr.ToSharedRef()->Id : TEXT("");

	// When the selection changes, we always generate another widget to represent the content area of the combobox.
	if ( ComboBoxContent.IsValid() )
	{
		UpdateOrGenerateWidget(CurrentOptionPtr);
	}

	if ( !IsDesignTime() )
	{
		OnSelectionChanged.Broadcast(Item.IsValid() ? *Item : FSelectionSettingEntry(), SelectionType);
	}
}

/** @brief Broadcasts that the combo-box menu is opening. */
void ULimenComboBoxSettingEntry::HandleOpening()
{
	OnOpening.Broadcast();
}

#if WITH_EDITOR

/** @brief Returns the editor palette category for this widget. */
const FText ULimenComboBoxSettingEntry::GetPaletteCategory()
{
	return NSLOCTEXT("ComboBoxSettingEntry", "Input", "Input");
}

#endif

/////////////////////////////////////////////////////
