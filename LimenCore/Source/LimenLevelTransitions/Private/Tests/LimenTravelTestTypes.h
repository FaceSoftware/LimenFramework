// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Objects/LimenLoadingScreenParameters.h"
#include "Styling/CoreStyle.h"
#include "UMG/LimenLoadingScreenWidget.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Text/STextBlock.h"
#include <atomic>
#include "LimenTravelTestTypes.generated.h"

class SLimenTravelPaintProbe : public SBorder
{
public:
	inline static std::atomic<int32> PaintCalls{0};

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& CullingRect,
		FSlateWindowElementList& DrawElements, int32 LayerId, const FWidgetStyle& Style, bool bParentEnabled) const override
	{
		++PaintCalls;
		return SBorder::OnPaint(Args, Geometry, CullingRect, DrawElements, LayerId, Style, bParentEnabled);
	}
};

UCLASS(Transient)
class ULimenTravelLoadingScreenWidget : public ULimenLoadingScreenWidget
{
	GENERATED_BODY()
protected:
	virtual TSharedRef<SWidget> RebuildWidget() override
	{
		return SNew(SLimenTravelPaintProbe)
			.BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
			.BorderBackgroundColor(FLinearColor(0.02f, 0.1f, 0.6f, 1.f))
			.HAlign(HAlign_Center).VAlign(VAlign_Center)
			[SNew(STextBlock).Text(FText::FromString(TEXT("Limen transient travel fixture")))];
	}
};

UCLASS(Transient)
class ULimenTravelLoadingScreenParameters : public ULimenLoadingScreenParameters
{
	GENERATED_BODY()
public:
	ULimenTravelLoadingScreenParameters()
	{
		LoadingScreenWidget = ULimenTravelLoadingScreenWidget::StaticClass();
		Behaviour = ELimenLoadingScreenBehaviour::Timed;
		MinimumDisplayTime = 0.25f;
	}
};

struct FLimenTravelActorProbe
{
	int32 Ends = 0;
	EEndPlayReason::Type Reason = EEndPlayReason::Destroyed;
};

UCLASS(Transient)
class ALimenTravelSentinel : public AActor
{
	GENERATED_BODY()
public:
	TSharedPtr<FLimenTravelActorProbe> Probe;
protected:
	virtual void EndPlay(const EEndPlayReason::Type Reason) override
	{
		if (Probe.IsValid()) { ++Probe->Ends; Probe->Reason = Reason; }
		Super::EndPlay(Reason);
	}
};