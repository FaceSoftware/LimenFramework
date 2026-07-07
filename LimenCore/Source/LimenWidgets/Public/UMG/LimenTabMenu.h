// Copyright FaceSoftware. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Buttons/LimenButton.h"
#include "Components/Widget.h"
#include "LimenTabMenu.generated.h"


USTRUCT(BlueprintType)
struct FTabData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName Id;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText TabTitle;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TSubclassOf<ULimenButton> TabButtonClass;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TSubclassOf<UWidget> TabMenuClass;
};


/**
 * 
 */
UCLASS()
class LIMENWIDGETS_API ULimenTabMenu : public UWidget
{
	GENERATED_BODY()

public:
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FTabButtonClicked, const FName&, ButtonId);
	UPROPERTY(BlueprintAssignable)
	FTabButtonClicked OnButtonClicked;
	UPROPERTY(BlueprintAssignable)
	ULimenButton::FButtonDelegate OnButtonSelected;
	UPROPERTY(BlueprintAssignable)
	ULimenButton::FButtonDelegate OnButtonUnselected;
	
	virtual void ReleaseSlateResources(const bool bReleaseChildren) override;
	virtual void BeginDestroy() override;

	UFUNCTION(BlueprintCallable)
	UWidget* AddTab(const FTabData& TabData, int32 Index = -1);
	template<typename T>
	T* AddTab(const FTabData& TabData, const int32 Index = -1)
	{
		static_assert(TIsDerivedFrom<T, UWidget>::IsDerived);
		return Cast<T>(AddTab(TabData, Index));
	}
	UFUNCTION(BlueprintCallable)
	UWidget* GetTabWidget(const FName TabId) const;
	template<typename T>
	T* GetTabWidget(const FName TabId) const
	{
		static_assert(TIsDerivedFrom<T, UWidget>::IsDerived);
		return Cast<T>(GetTabWidget(TabId));
	}
	
	void ClearTabs();

protected:
	UPROPERTY(EditAnywhere)
	TArray<FTabData> Tabs;

	virtual TSharedRef<SWidget> RebuildWidget() override;

	UFUNCTION()
	virtual void ButtonClicked(ULimenButton* Button);

private:
	struct FTabInstanceData
	{
		FTabInstanceData(ULimenButton* Button, UWidget* TabInstance, const FName& Id)
			: TabButtonInstance(Button), TabInstance(TabInstance), Id(Id) {}
		
		~FTabInstanceData()
		{
			if (TabButtonInstance.IsValid())
			{
				TabButtonInstance->ReleaseSlateResources(true);
				TabButtonInstance.Reset();
			}
			if (TabInstance.IsValid())
			{
				TabInstance->ReleaseSlateResources(true);
				TabInstance.Reset();
			}
		}

		TStrongObjectPtr<ULimenButton> TabButtonInstance;
		TStrongObjectPtr<UWidget> TabInstance;
		FName Id;

		bool operator==(const ULimenButton* Button) const
		{
			return Button == TabButtonInstance.Get();
		}
		bool operator==(const UWidget* Tab) const
		{
			return Tab == TabInstance.Get();
		}
		bool operator==(const FName& InId) const
		{
			return InId == Id;
		}
		operator bool() const
		{
			return TabButtonInstance.IsValid();
		}
	};

	TArray<FTabInstanceData> TabInstanceData;
	
	TSharedPtr<SWidgetSwitcher> TabSwitcher;
	TSharedPtr<SHorizontalBox> ButtonsContainer;
	
	TWeakPtr<SWidget> ActiveTabWidget;

	UFUNCTION() void ButtonSelected(ULimenButton* Button);
	UFUNCTION() void ButtonUnselected(ULimenButton* Button);

	UWidget* AddTab_Internal(const FTabData& TabData);
	bool SetActiveTab_Internal(const int32 Index);
	void SetFirstActiveTab_Internal();
	
	void SetupTabNavigation();
};
