// Copyright FaceSoftware. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Buttons/LimenButton.h"
#include "Components/Widget.h"
#include "LimenTabMenu.generated.h"


/** Configuration used to create one tab button and its associated content. */
USTRUCT(BlueprintType)
struct FTabData
{
	GENERATED_BODY()

	/** Unique identifier used to retrieve and activate the tab. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName Id;
	/** Visible title presented by the tab button. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText TabTitle;
	/** Button class used to represent this tab. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TSubclassOf<ULimenButton> TabButtonClass;
	/** Widget class instantiated as the tab's content. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TSubclassOf<UWidget> TabMenuClass;
};


/** Widget that manages a button row and switchable tab content. */
UCLASS()
class LIMENWIDGETS_API ULimenTabMenu : public UWidget
{
	GENERATED_BODY()

public:
	/** Broadcast when a tab button is clicked, including its identifier. */
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FTabButtonClicked, const FName&, ButtonId);
	/** Broadcast when a tab button is clicked. */
	UPROPERTY(BlueprintAssignable)
	FTabButtonClicked OnButtonClicked;
	/** Broadcast when a tab button becomes selected. */
	UPROPERTY(BlueprintAssignable)
	ULimenButton::FButtonDelegate OnButtonSelected;
	/** Broadcast when a tab button becomes unselected. */
	UPROPERTY(BlueprintAssignable)
	ULimenButton::FButtonDelegate OnButtonUnselected;
	
	/** Releases Slate resources used by the tab layout. */
	virtual void ReleaseSlateResources(const bool bReleaseChildren) override;
	/** Cleans up tab instances during UObject destruction. */
	virtual void BeginDestroy() override;

	/** Adds a tab and returns its created content widget. */
	UFUNCTION(BlueprintCallable)
	UWidget* AddTab(const FTabData& TabData, int32 Index = -1);
	/** Adds a tab and casts its content widget to the requested type. */
	template<typename T>
	T* AddTab(const FTabData& TabData, const int32 Index = -1)
	{
		static_assert(TIsDerivedFrom<T, UWidget>::IsDerived);
		return Cast<T>(AddTab(TabData, Index));
	}
	/** Returns the content widget associated with a tab identifier. */
	UFUNCTION(BlueprintCallable)
	UWidget* GetTabWidget(const FName TabId) const;
	/** Returns tab content cast to the requested widget type. */
	template<typename T>
	T* GetTabWidget(const FName TabId) const
	{
		static_assert(TIsDerivedFrom<T, UWidget>::IsDerived);
		return Cast<T>(GetTabWidget(TabId));
	}
	
	/** Removes all tabs and their instantiated widgets. */
	void ClearTabs();

protected:
	/** Tab configurations used to build the menu. */
	UPROPERTY(EditAnywhere)
	TArray<FTabData> Tabs;

	/** Builds the Slate tab buttons and content switcher. */
	virtual TSharedRef<SWidget> RebuildWidget() override;

	/** Handles a tab button click. */
	UFUNCTION()
	virtual void ButtonClicked(ULimenButton* Button);

private:
	struct FTabInstanceData
	{
		/** Stores a tab's button, content instance, and identifier. */
		FTabInstanceData(ULimenButton* Button, UWidget* TabInstance, const FName& Id)
			: TabButtonInstance(Button), TabInstance(TabInstance), Id(Id) {}
		
		/** Releases this tab record. */
		~FTabInstanceData() = default;

		/** Strong reference to the tab button instance. */
		TStrongObjectPtr<ULimenButton> TabButtonInstance;
		/** Strong reference to the tab content instance. */
		TStrongObjectPtr<UWidget> TabInstance;
		/** Identifier used to locate this tab. */
		FName Id;

		/** Tests whether the supplied button matches this record. */
		bool operator==(const ULimenButton* Button) const
		{
			return Button == TabButtonInstance.Get();
		}
		/** Tests whether the supplied content widget matches this record. */
		bool operator==(const UWidget* Tab) const
		{
			return Tab == TabInstance.Get();
		}
		/** Tests whether the supplied identifier matches this record. */
		bool operator==(const FName& InId) const
		{
			return InId == Id;
		}
		/** Reports whether this record has a valid button instance. */
		operator bool() const
		{
			return TabButtonInstance.IsValid();
		}
	};

	/** Instances corresponding to the configured tabs. */
	TArray<FTabInstanceData> TabInstanceData;
	
	/** Slate switcher containing tab content. */
	TSharedPtr<SWidgetSwitcher> TabSwitcher;
	/** Slate container holding tab buttons. */
	TSharedPtr<SHorizontalBox> ButtonsContainer;
	
	/** Currently active tab content widget. */
	TWeakPtr<SWidget> ActiveTabWidget;

	/** Handles tab selection notifications. */
	UFUNCTION() void ButtonSelected(ULimenButton* Button);
	/** Handles tab unselection notifications. */
	UFUNCTION() void ButtonUnselected(ULimenButton* Button);

	/** Creates a tab's widgets and registers them at the supplied live index. */
	UWidget* AddTab_Internal(const FTabData& TabData, int32 Index);
	/** Activates the tab at the supplied index. */
	bool SetActiveTab_Internal(const int32 Index);
	/** Activates the first available tab. */
	void SetFirstActiveTab_Internal();
	
	/** Configures navigation between tab buttons. */
	void SetupTabNavigation();
};
