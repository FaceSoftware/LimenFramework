// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/LimenBaseHudWidget.h"
#include "LimenLoadingScreenWidget.generated.h"


class ALimenBaseHUD;
/**
 * 
 */
UCLASS()
class LIMENLEVELTRANSITIONS_API ULimenLoadingScreenWidget : public ULimenWidget
{
	GENERATED_BODY()

public:	
	explicit ULimenLoadingScreenWidget(const FObjectInitializer& ObjectInitializer);
	
	virtual bool IsShowing() const override;
	virtual bool IsHiding() const override;
	
protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	
	virtual void PSOBatchingUpdated(const int32 Total, const int32 Left);
	virtual void LoadingCompleted();
	
private:
	/**
	 * @brief Overrides the default method to keep the widget persistent between level changes.
	 */
	virtual void ShowWidgetMethod() override;
	virtual void HideWidgetMethod() override;
	

	bool bIsShowing;
};
