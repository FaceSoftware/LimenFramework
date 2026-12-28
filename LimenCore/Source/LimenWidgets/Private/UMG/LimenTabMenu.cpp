// Copyright FaceSoftware. All Rights Reserved.


#include "UMG/LimenTabMenu.h"

#include "Components/VerticalBox.h"
#include "UMG/Buttons/LimenButton.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/Layout/SWidgetSwitcher.h"


void ULimenTabMenu::ReleaseSlateResources(const bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	
	TabSwitcher.Reset();
	ButtonsContainer.Reset();
	TabInstanceData.Reset();
}

void ULimenTabMenu::BeginDestroy()
{
	TabInstanceData.Empty();
	Super::BeginDestroy();
}

UWidget* ULimenTabMenu::AddTab(const FTabData& TabData, const int32 Index)
{
	const int32 TabIndex = Tabs.IsValidIndex(Index) ? Index : Tabs.Num();
	Tabs.Insert(TabData, TabIndex);

	// Without the Slate containers, RebuildWidget creates the tab later
	if (!ButtonsContainer.IsValid() || !TabSwitcher.IsValid()) { return nullptr; }

	// Only entries with a button class have a live tab
	int32 LiveIndex = 0;
	for (int32 i = 0; i < TabIndex; ++i)
	{
		if (Tabs[i].TabButtonClass) { ++LiveIndex; }
	}

	// ClearTabs keeps the Tabs entries, so the live list can be shorter
	UWidget* TabMenu = AddTab_Internal(TabData, FMath::Min(LiveIndex, TabInstanceData.Num()));
	SetupTabNavigation();
	return TabMenu;
}

UWidget* ULimenTabMenu::GetTabWidget(const FName TabId) const
{
	const FTabInstanceData* Data = TabInstanceData.FindByKey(TabId);
	if (!Data) return nullptr;

	return Data->TabInstance.Get();
}

void ULimenTabMenu::ClearTabs()
{
	if (ButtonsContainer.IsValid()) { ButtonsContainer->ClearChildren(); }
	for (auto& Data : TabInstanceData)
	{
		if (TabSwitcher.IsValid() && Data.TabInstance.IsValid())
		{
			TabSwitcher->RemoveSlot(Data.TabInstance->TakeWidget());
		}
	}
	TabInstanceData.Empty();
	ActiveTabWidget.Reset();
}

TSharedRef<SWidget> ULimenTabMenu::RebuildWidget()
{
	TabSwitcher = SNew(SWidgetSwitcher);
	ButtonsContainer = SNew(SHorizontalBox);

	TabInstanceData.Empty(Tabs.Num());
	for (const auto& Data : Tabs)
	{
		AddTab_Internal(Data, TabInstanceData.Num());
	}
	
	SetFirstActiveTab_Internal();
	SetupTabNavigation();

	TSharedRef<SVerticalBox> Root = SNew(SVerticalBox)
		.Clipping(EWidgetClipping::ClipToBounds)
			+ SVerticalBox::Slot() // Buttons
			.HAlign(HAlign_Fill)
			.VAlign(VAlign_Top)
			.SizeParam(FAuto())
			[
				ButtonsContainer.ToSharedRef()
			]
			+ SVerticalBox::Slot() // Menus
			.HAlign(HAlign_Fill)
			.VAlign(VAlign_Fill)
			.SizeParam(FStretchContent())
			[
				TabSwitcher.ToSharedRef()
			];

	return Root;
}

void ULimenTabMenu::ButtonClicked(ULimenButton* Button)
{
	const int32 Index = TabInstanceData.IndexOfByKey(Button);
	if (Index == INDEX_NONE) return;

	if (TabInstanceData[Index].TabInstance.IsValid() && TabInstanceData[Index].TabInstance->TakeWidget() != ActiveTabWidget)
	{
		SetActiveTab_Internal(Index);
	}

	OnButtonClicked.Broadcast(TabInstanceData[Index].Id);
}

void ULimenTabMenu::ButtonSelected(ULimenButton* Button)
{
	OnButtonSelected.Broadcast(Button);
}

void ULimenTabMenu::ButtonUnselected(ULimenButton* Button)
{
	OnButtonUnselected.Broadcast(Button);
}

UWidget* ULimenTabMenu::AddTab_Internal(const FTabData& TabData, const int32 Index)
{
	if (!TabData.TabButtonClass) { return nullptr; }
	
	auto* TempButton = NewObject<ULimenButton>(this, TabData.TabButtonClass.Get());
	TempButton->SetClipping(EWidgetClipping::ClipToBounds);
	TempButton->SetButtonText(TabData.TabTitle);
	TempButton->OnButtonClickedEvent.AddDynamic(this, &ULimenTabMenu::ButtonClicked);
	TempButton->OnButtonSelected.AddDynamic(this, &ULimenTabMenu::ButtonSelected);
	TempButton->OnButtonUnselected.AddDynamic(this, &ULimenTabMenu::ButtonUnselected);

	auto ButtonSlot = ButtonsContainer->InsertSlot(Index);
	ButtonSlot.AttachWidget(TempButton->TakeWidget());
	ButtonSlot.HAlign(HAlign_Fill);
	ButtonSlot.VAlign(VAlign_Fill);
	ButtonSlot.SizeParam(FStretchContent());
	ButtonsContainer->Invalidate(EInvalidateWidgetReason::ChildOrder);

	UWidget* TempMenu = nullptr;
	if (TabData.TabMenuClass)
	{
		TempMenu = NewObject<UWidget>(this, TabData.TabMenuClass.Get());
		TempMenu->SetClipping(EWidgetClipping::ClipToBounds);

		auto MenuSlot = TabSwitcher->AddSlot(0);
		MenuSlot.AttachWidget(TempMenu->TakeWidget());
		MenuSlot.HAlign(HAlign_Fill);
		MenuSlot.VAlign(VAlign_Fill);
		TabSwitcher->Invalidate(EInvalidateWidgetReason::ChildOrder);
	}
	
	TabInstanceData.Insert(FTabInstanceData(TempButton, TempMenu, TabData.Id), Index);

	if (!ActiveTabWidget.IsValid()) { SetActiveTab_Internal(0); }
	
	return TempMenu;
}

bool ULimenTabMenu::SetActiveTab_Internal(const int32 Index)
{
	if (!TabInstanceData.IsValidIndex(Index)) { return false; }
	if (!TabInstanceData[Index].TabInstance.IsValid()) { return false; }

	ActiveTabWidget = TabInstanceData[Index].TabInstance->TakeWidget();	
	TabSwitcher->SetActiveWidget(ActiveTabWidget.Pin().ToSharedRef()); 

	for (TArray<FTabInstanceData>::SizeType i = 0; i < TabInstanceData.Num(); ++i)
	{
		TabInstanceData[i].TabButtonInstance->SetButtonSelectedState(i == Index);
		TabInstanceData[i].TabButtonInstance->SetNavigationRuleExplicit(
			EUINavigation::Down, TabInstanceData[Index].TabInstance.Get());
	}

	return true;
}

void ULimenTabMenu::SetFirstActiveTab_Internal()
{
	for (int i = 0; i < TabInstanceData.Num(); ++i)
	{
		if (SetActiveTab_Internal(i)) { return; }
	}
}

void ULimenTabMenu::SetupTabNavigation()
{
	if (TabInstanceData.IsEmpty()) { return; }
	
	ULimenButton* PreviousButton = nullptr;
	for (const FTabInstanceData& TabData : TabInstanceData)
	{
		ULimenButton* ButtonPtr = TabData.TabButtonInstance.Get();
		check(ButtonPtr)
		UWidget* TabPtr = TabData.TabInstance.Get();
		
		if (PreviousButton)
		{
			PreviousButton->SetNavigationRuleExplicit(EUINavigation::Right, ButtonPtr);
		}
		
		ButtonPtr->SetNavigationRuleExplicit(EUINavigation::Left, PreviousButton);
		ButtonPtr->SetNavigationRuleBase(EUINavigation::Right, EUINavigationRule::Stop);
		ButtonPtr->SetNavigationRuleBase(EUINavigation::Up, EUINavigationRule::Stop);
		ButtonPtr->SetNavigationRuleExplicit(EUINavigation::Down, TabPtr);
		ButtonPtr->SetNavigationRuleBase(EUINavigation::Next, EUINavigationRule::Stop);
		ButtonPtr->SetNavigationRuleExplicit(EUINavigation::Previous, PreviousButton);
		
		PreviousButton = ButtonPtr;
	}
	
	// Wrap-around is applied last so the rules above do not overwrite it
	auto* FirstTabButton = TabInstanceData[0].TabButtonInstance.Get();
	auto* LastTabButton = TabInstanceData.Last().TabButtonInstance.Get();
	
	FirstTabButton->SetNavigationRuleExplicit(EUINavigation::Left, LastTabButton);
	LastTabButton->SetNavigationRuleExplicit(EUINavigation::Right, FirstTabButton);
}
