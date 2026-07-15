// Copyright FaceSoftware. All rights reserved.


#include "UMG/LimenComboBoxSettingEntry.h"

#include "Widgets/SNullWidget.h"
#include "UObject/EditorObjectVersion.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/Font.h"
#include "Settings/LimenSelectionSetting.h"
#include "Styling/DefaultStyleCache.h"
#include "Styling/UMGCoreStyle.h"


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

void ULimenComboBoxSettingEntry::PostInitProperties()
{
	Super::PostInitProperties();

	// Initialize the set of options from the default set only once.
	for (const FSelectionSettingEntry& DefaultOption : DefaultOptions)
	{
		AddOption(DefaultOption);
	}
}

void ULimenComboBoxSettingEntry::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);

	MyComboBox.Reset();
	ComboBoxContent.Reset();
}

void ULimenComboBoxSettingEntry::Serialize(FArchive& Ar)
{
	Super::Serialize(Ar);

	Ar.UsingCustomVersion(FEditorObjectVersion::GUID);
}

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

void ULimenComboBoxSettingEntry::AddOption(const FSelectionSettingEntry& Option)
{
	Options.Add(MakeShareable(new FSelectionSettingEntry(Option)));

	RefreshOptions();
}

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

FSelectionSettingEntry ULimenComboBoxSettingEntry::GetOptionAtIndex(int32 Index) const
{
	if (Index >= 0 && Index < Options.Num())
	{
		return *(Options[Index]);
	}
	return FSelectionSettingEntry();
}

void ULimenComboBoxSettingEntry::ClearOptions()
{
	ClearSelection();

	Options.Empty();

	if ( MyComboBox.IsValid() )
	{
		MyComboBox->RefreshOptions();
	}
}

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

void ULimenComboBoxSettingEntry::RefreshOptions()
{
	if ( MyComboBox.IsValid() )
	{
		MyComboBox->RefreshOptions();
	}
}

void ULimenComboBoxSettingEntry::SetSelectedOption(const FName& OptionId)
{
	const int32 InitialIndex = FindOptionIndex(OptionId);
	SetSelectedIndex(InitialIndex);
}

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
FSelectionSettingEntry ULimenComboBoxSettingEntry::GetSelectedOption() const
{
	if (CurrentOptionPtr.IsValid())
	{
		return *CurrentOptionPtr;
	}
	return FSelectionSettingEntry();
}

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

int32 ULimenComboBoxSettingEntry::GetOptionCount() const
{
	return Options.Num();
}

bool ULimenComboBoxSettingEntry::IsOpen() const
{
	return MyComboBox.IsValid() && MyComboBox->IsOpen();
}

PRAGMA_DISABLE_DEPRECATION_WARNINGS
void  ULimenComboBoxSettingEntry::SetContentPadding(FMargin InPadding)
{
	ContentPadding = InPadding;
	if (MyComboBox.IsValid())
	{
		MyComboBox->SetButtonContentPadding(InPadding);
	}
}

FMargin  ULimenComboBoxSettingEntry::GetContentPadding() const
{
	return ContentPadding;
}

void ULimenComboBoxSettingEntry::SetEnableGamepadNavigationMode(bool InEnableGamepadNavigationMode)
{
	EnableGamepadNavigationMode = InEnableGamepadNavigationMode;
	if (MyComboBox.IsValid())
	{
		MyComboBox->SetEnableGamepadNavigationMode(EnableGamepadNavigationMode);
	}
}

bool ULimenComboBoxSettingEntry::IsEnableGamepadNavigationMode() const
{
	return EnableGamepadNavigationMode;
}

bool ULimenComboBoxSettingEntry::IsHasDownArrow() const
{
	return HasDownArrow;
}

void ULimenComboBoxSettingEntry::SetHasDownArrow(bool InHasDownArrow)
{
	HasDownArrow = InHasDownArrow;
	if (MyComboBox.IsValid())
	{
		MyComboBox->SetHasDownArrow(HasDownArrow);
	}
}

float ULimenComboBoxSettingEntry::GetMaxListHeight() const
{
	return MaxListHeight;
}

void ULimenComboBoxSettingEntry::SetMaxListHeight(float InMaxHeight)
{
	MaxListHeight = InMaxHeight;
	if (MyComboBox.IsValid())
	{
		MyComboBox->SetMaxHeight(MaxListHeight);
	}
}

const FSlateFontInfo&  ULimenComboBoxSettingEntry::GetFont() const
{
	return Font;
}

const FComboBoxStyle& ULimenComboBoxSettingEntry::GetWidgetStyle() const
{
	return WidgetStyle;
}

const FTableRowStyle& ULimenComboBoxSettingEntry::GetItemStyle() const
{
	return ItemStyle;
}

const FScrollBarStyle& ULimenComboBoxSettingEntry::GetScrollBarStyle() const
{
	return ScrollBarStyle;
}

bool ULimenComboBoxSettingEntry::IsFocusable() const
{
	return bIsFocusable;
}

FSlateColor ULimenComboBoxSettingEntry::GetForegroundColor() const
{
	return ForegroundColor;
}

void ULimenComboBoxSettingEntry::SetWidgetStyle(const FComboBoxStyle& InWidgetStyle)
{
	WidgetStyle = InWidgetStyle;
	if (MyComboBox.IsValid())
	{
		MyComboBox->InvalidateStyle();
	}
}

void ULimenComboBoxSettingEntry::SetItemStyle(const FTableRowStyle& InItemStyle)
{
	ItemStyle = InItemStyle;
	if (MyComboBox.IsValid())
	{
		MyComboBox->InvalidateItemStyle();
	}
}

void ULimenComboBoxSettingEntry::InitScrollBarStyle(const FScrollBarStyle& InScrollBarStyle)
{
	ensureMsgf(!MyComboBox.IsValid(), TEXT("The widget is already created."));
	ScrollBarStyle = InScrollBarStyle;
}

void ULimenComboBoxSettingEntry::InitFont(const FSlateFontInfo& InFont)
{
	ensureMsgf(!MyComboBox.IsValid(), TEXT("The widget is already created."));
	Font = InFont;
}

void ULimenComboBoxSettingEntry::InitIsFocusable(const bool InIsFocusable)
{
	ensureMsgf(!MyComboBox.IsValid(), TEXT("The widget is already created."));
	bIsFocusable = InIsFocusable;
}

void ULimenComboBoxSettingEntry::InitForegroundColor(const FSlateColor& InForegroundColor)
{
	ensureMsgf(!MyComboBox.IsValid(), TEXT("The widget is already created."));
	ForegroundColor = InForegroundColor;
}

PRAGMA_ENABLE_DEPRECATION_WARNINGS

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

void ULimenComboBoxSettingEntry::HandleOpening()
{
	OnOpening.Broadcast();
}

#if WITH_EDITOR

const FText ULimenComboBoxSettingEntry::GetPaletteCategory()
{
	return NSLOCTEXT("ComboBoxSettingEntry", "Input", "Input");
}

#endif

/////////////////////////////////////////////////////
