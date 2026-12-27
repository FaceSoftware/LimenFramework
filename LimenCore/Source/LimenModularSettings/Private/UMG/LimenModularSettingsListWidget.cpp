// Copyright FaceSoftware. All Rights Reserved.


#include "UMG/LimenModularSettingsListWidget.h"

#include "Components/VerticalBox.h"
#include "Engine/GameInstance.h"
#include "Settings/LimenSelectionSetting.h"
#include "Settings/LimenValueSetting.h"
#include "Subsystems/LimenModularSettingsSubsystem.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Text/STextBlock.h"


/** @brief Initializes a setting widget as visible. */
ULimenSettingWidget::ULimenSettingWidget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	SetVisibilityInternal(ESlateVisibility::Visible);
}

/** @brief Binds this widget to setting notifications and invokes its binding hook when constructed. */
void ULimenSettingWidget::BindSetting(ULimenSetting* InSetting)
{
	if (SettingPtr.IsValid())
	{
		SettingPtr->GetOnSettingUpdated().Remove(SettingUpdatedDelegateHandle);
		SettingPtr->GetOnSettingApplied().Remove(SettingAppliedDelegateHandle);
		SettingPtr->GetOnSettingEditableStateChanged().Remove(SettingEditableStateChangedDelegateHandle);
		SettingPtr->GetOnSettingPossibleValuesUpdated().Remove(SettingPossibleValuesUpdatedDelegateHandle);
	}
	
	SettingPtr = InSetting;
	
	if (SettingPtr.IsValid())
	{
		SettingUpdatedDelegateHandle = SettingPtr->GetOnSettingUpdated().AddUObject(this, &ThisClass::SettingUpdated);
		SettingAppliedDelegateHandle = SettingPtr->GetOnSettingApplied().AddUObject(this, &ThisClass::SettingApplied);
		SettingEditableStateChangedDelegateHandle = SettingPtr->GetOnSettingEditableStateChanged().AddUObject(this, &ThisClass::SettingEditableStateChanged);
		SettingPossibleValuesUpdatedDelegateHandle = SettingPtr->GetOnSettingPossibleValuesUpdated().AddUObject(this, &ThisClass::SettingPossibleValuesUpdated);
	}
	
	if (IsConstructed()) { SettingBound(SettingPtr.Get()); }
}

/** @brief Resolves the configured setting and initializes the widget after construction. */
void ULimenSettingWidget::NativeConstruct()
{
	Super::NativeConstruct();
	
	if (BoundSettingSubsystem && BoundSettingClass && !SettingPtr.IsValid())
	{
		if (const ULocalPlayer* LocalPlayer = GetPlayerContext().GetLocalPlayer())
		if (ULocalPlayerSubsystem* Subsystem = LocalPlayer->GetSubsystemBase(BoundSettingSubsystem))
		{
			const auto* ModularSettingsSubsystem = CastChecked<ULimenModularSettingsSubsystem>(Subsystem);
			if (ULimenSetting* Setting = ModularSettingsSubsystem->GetSetting(BoundSettingClass))
			{
				// BindSetting() already calls SettingBound() for a constructed widget.
				BindSetting(Setting);
				return;
			}
		}
	}
	
	if (LIKELY(SettingPtr.IsValid()))
	{
		SettingBound(SettingPtr.Get());
	}
}

/** @brief Binds the base widget and stores the numeric setting reference. */
void ULimenValueSettingWidget::BindSetting(ULimenSetting* InSetting)
{
	BoundSetting = CastChecked<ULimenValueSetting>(InSetting, ECastCheckedType::NullAllowed);
	Super::BindSetting(InSetting);
}

/** @brief Binds the base widget and stores the selection setting reference. */
void ULimenSelectionSettingWidget::BindSetting(ULimenSetting* InSetting)
{
	BoundSetting = CastChecked<ULimenSelectionSetting>(InSetting, ECastCheckedType::NullAllowed);
	Super::BindSetting(InSetting);
}

/** @brief Initializes the default alignments for categories and setting entries. */
ULimenSettingsListWidget::ULimenSettingsListWidget()
{
	SettingVerticalAlignment = VAlign_Top;
	SettingHorizontalAlignment = HAlign_Fill;
	CategoryVerticalAlignment = VAlign_Top;
	CategoryHorizontalAlignment = HAlign_Fill;
	CategoryTextJustification = ETextJustify::Left;
}

/** @brief Builds the categorized, scrollable settings list and resolves navigation. */
TSharedRef<SWidget> ULimenSettingsListWidget::RebuildWidget()
{
	SettingEntries.Reset();
	ResolveSubsystem();
	
	const TSharedRef<SScrollBox> SettingsContainer = SNew(SScrollBox)
		.Clipping(EWidgetClipping::Inherit)
		.Orientation(Orient_Vertical);

	if (!AreParamsValid()) return SettingsContainer;
	
	APlayerController* OwningController = Subsystem->GetCurrentPlayerController();
	if (!OwningController) { OwningController = GetOwningPlayer(); }
	if (!OwningController) return SettingsContainer;
	
	for (const auto& Category : Subsystem->GetCategoriesInAlphabeticalOrder())
	{
		const TSharedRef<SVerticalBox> CategoryContainer = SNew(SVerticalBox)
			+SVerticalBox::Slot()
			.SizeParam(FAuto())
			[
				SNew(STextBlock)
					.Text(Category)
					.ColorAndOpacity(CategoryTextColor)
					.Font(CategoryFont)
					.Justification(CategoryTextJustification)
					.Margin(CategoryTextMargin)
			];
		
		for (auto* Setting : Subsystem->GetAllItemsOfCategory<ULimenSetting>(Category))
		{
			TSubclassOf<ULimenSettingWidget> WidgetClass = GetSettingWidget(Setting);
			if (!WidgetClass) continue;
			
			auto* TempWidget = CreateWidget<ULimenSettingWidget>(OwningController, WidgetClass);
			if (!TempWidget) continue;
			TempWidget->BindSetting(Setting);

			CategoryContainer->AddSlot()
				.VAlign(SettingVerticalAlignment)
				.HAlign(SettingHorizontalAlignment)
				.SizeParam(FAuto())
				.AttachWidget(TempWidget->TakeWidget());
			
			SettingEntries.Push(TWeakObjectPtr(TempWidget));
		}

		SettingsContainer->AddSlot()
			.VAlign(CategoryVerticalAlignment)
			.HAlign(CategoryHorizontalAlignment)
			.SizeParam(FAuto())
			.AttachWidget(CategoryContainer);
	}
	
	ResolveNavigation();

	return SettingsContainer;
}

/** @brief Returns whether the settings subsystem has been resolved. */
bool ULimenSettingsListWidget::AreParamsValid() const
{
	return Subsystem.IsValid();
}

/** @brief Resolves the configured subsystem for the owning local player. */
void ULimenSettingsListWidget::ResolveSubsystem()
{
	if (!ModularSettingsSubsystem) return;
	const ULocalPlayer* LocalPlayer = GetOwningLocalPlayer();
	if (!LocalPlayer)
	{
		if (!GetWorld()) return;
		LocalPlayer = GetWorld()->GetFirstLocalPlayerFromController();
	}
	if (!LocalPlayer) { return; }
	
	const TArray<ULimenModularSettingsSubsystem*> SubsystemArray = LocalPlayer->GetSubsystemArrayCopy<ULimenModularSettingsSubsystem>();
	ULimenModularSettingsSubsystem* const* SubsystemPtr = SubsystemArray.FindByPredicate([this] (const ULimenModularSettingsSubsystem* Test)
	{
		return Test->GetClass() == ModularSettingsSubsystem.Get();
	});
	
	if (!SubsystemPtr)
	{
		Subsystem.Reset();
	}
	else
	{
		Subsystem = *SubsystemPtr;
	}
}

/** @brief Configures sequential navigation between generated setting widgets. */
void ULimenSettingsListWidget::ResolveNavigation()
{
	if (SettingEntries.IsEmpty()) { return; }
	
	{
		const TWeakObjectPtr<ULimenSettingWidget>& First = SettingEntries[0];
		const TWeakObjectPtr<ULimenSettingWidget>& Last = SettingEntries.Last();
		
		First->SetNavigationRuleExplicit(EUINavigation::Up, Last.Get());
		First->SetNavigationRuleExplicit(EUINavigation::Previous, Last.Get());
		
		Last->SetNavigationRuleExplicit(EUINavigation::Down, First.Get());
		Last->SetNavigationRuleExplicit(EUINavigation::Next, First.Get());
	}
	
	TWeakObjectPtr<ULimenSettingWidget> PreviousWidget = nullptr;
	for (const auto& Widget : SettingEntries)
	{
		Widget->SetNavigationRuleBase(EUINavigation::Left, EUINavigationRule::Stop);
		Widget->SetNavigationRuleBase(EUINavigation::Right, EUINavigationRule::Stop);
		
		if (PreviousWidget.IsValid())
		{
			Widget->SetNavigationRuleExplicit(EUINavigation::Up, PreviousWidget.Get());
			PreviousWidget->SetNavigationRuleExplicit(EUINavigation::Down, Widget.Get());
		}
		
		PreviousWidget = Widget;
	}
	
	SettingEntries[0]->BuildNavigation();
}

TSubclassOf<ULimenSettingWidget> ULimenSettingsListWidget::GetSettingWidget(const ULimenSetting* Setting)
{
	for (auto& SettingWidgetClass : SettingWidgetClasses)
	{
		if (Setting->IsA(SettingWidgetClass.Key)) return SettingWidgetClass.Value;
	}

	return nullptr;
}
