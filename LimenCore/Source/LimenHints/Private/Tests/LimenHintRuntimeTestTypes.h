// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Objects/LimenHint.h"
#include "UMG/LimenHintWidget.h"
#include "LimenHintRuntimeTestTypes.generated.h"

/** Hint widget fixture that records display and removal requests. */
UCLASS()
class ULimenHintRuntimeWidget : public ULimenHintWidget
{
	GENERATED_BODY()
public:
	/** Creates the widget initially collapsed. */
	ULimenHintRuntimeWidget(const FObjectInitializer& Initializer) : Super(Initializer) { SetVisibility(ESlateVisibility::Collapsed); }
	/** Number of requests to show the widget. */
	int32 Shows = 0;
	/** Number of requests to remove the widget. */
	int32 Removes = 0;
	/** Reports whether the widget is visible. */
	virtual bool IsShowing() const override { return GetVisibility() == ESlateVisibility::Visible; }
	/** Reports whether the widget is not visible. */
	virtual bool IsHiding() const override { return !IsShowing(); }
	/** Counts removal requests and collapses the widget. */
	virtual void RemoveFromParent() override { ++Removes; SetVisibility(ESlateVisibility::Collapsed); }
private:
	/** Counts a request to show the widget. */
	virtual void ShowWidgetMethod() override { ++Shows; }
};

/** Hint object fixture exposing show/hide requests and a deterministic text provider. */
UCLASS()
class ULimenHintRuntimeObject : public ULimenHint
{
	GENERATED_BODY()
public:
	/** Requests that the hint be shown. */
	void RequestShow() { ShowHint(); }
	/** Requests that the hint be hidden. */
	void RequestHide() { HideHint(); }
	/** Number of times hint text was requested. */
	int32 TextRequests = 0;
protected:
	/** Counts text requests and supplies fixed fixture strings. */
	virtual void SetHintText(FText& Title, FText& Body) override
	{
		++TextRequests;
		Title = FText::FromString(TEXT("Title"));
		Body = FText::FromString(TEXT("Body"));
	}
};