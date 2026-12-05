// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Objects/LimenHint.h"
#include "UMG/LimenHintWidget.h"
#include "LimenHintRuntimeTestTypes.generated.h"

UCLASS()
class ULimenHintRuntimeWidget : public ULimenHintWidget
{
	GENERATED_BODY()
public:
	ULimenHintRuntimeWidget(const FObjectInitializer& Initializer) : Super(Initializer) { SetVisibility(ESlateVisibility::Collapsed); }
	int32 Shows = 0;
	int32 Removes = 0;
	virtual bool IsShowing() const override { return GetVisibility() == ESlateVisibility::Visible; }
	virtual bool IsHiding() const override { return !IsShowing(); }
	virtual void RemoveFromParent() override { ++Removes; SetVisibility(ESlateVisibility::Collapsed); }
private:
	virtual void ShowWidgetMethod() override { ++Shows; }
};

UCLASS()
class ULimenHintRuntimeObject : public ULimenHint
{
	GENERATED_BODY()
public:
	void RequestShow() { ShowHint(); }
	void RequestHide() { HideHint(); }
	int32 TextRequests = 0;
protected:
	virtual void SetHintText(FText& Title, FText& Body) override
	{
		++TextRequests;
		Title = FText::FromString(TEXT("Title"));
		Body = FText::FromString(TEXT("Body"));
	}
};