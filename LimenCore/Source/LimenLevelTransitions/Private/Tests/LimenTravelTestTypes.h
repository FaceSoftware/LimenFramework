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

/**
 * @brief Slate border that counts OnPaint calls, used to verify transient content actually reached Slate.
 */
class SLimenTravelPaintProbe : public SBorder
{
public:
	/** @brief Global count of paint calls; reset by the travel test fixture around each transition. */
	inline static std::atomic<int32> PaintCalls{0};

	/** @brief Increments PaintCalls then delegates to SBorder::OnPaint. */
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& CullingRect,
		FSlateWindowElementList& DrawElements, int32 LayerId, const FWidgetStyle& Style, bool bParentEnabled) const override
	{
		++PaintCalls;
		return SBorder::OnPaint(Args, Geometry, CullingRect, DrawElements, LayerId, Style, bParentEnabled);
	}
};

/**
 * @brief Transient loading screen widget fixture that paints a solid border with the paint probe.
 */
UCLASS(Transient)
class ULimenTravelLoadingScreenWidget : public ULimenLoadingScreenWidget
{
	GENERATED_BODY()
protected:
	/** @brief Builds a paint-probe border with a label instead of relying on blueprint assets. */
	virtual TSharedRef<SWidget> RebuildWidget() override
	{
		return SNew(SLimenTravelPaintProbe)
			.BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
			.BorderBackgroundColor(FLinearColor(0.02f, 0.1f, 0.6f, 1.f))
			.HAlign(HAlign_Center).VAlign(VAlign_Center)
			[SNew(STextBlock).Text(FText::FromString(TEXT("Limen transient travel fixture")))];
	}
};

/**
 * @brief Transient loading screen parameters fixture: timed behaviour with a short minimum display time.
 */
UCLASS(Transient)
class ULimenTravelLoadingScreenParameters : public ULimenLoadingScreenParameters
{
	GENERATED_BODY()
public:
	/** @brief Constructor; wires the travel widget fixture, timed behaviour and a 0.25s minimum display time. */
	ULimenTravelLoadingScreenParameters()
	{
		LoadingScreenWidget = ULimenTravelLoadingScreenWidget::StaticClass();
		Behaviour = ELimenLoadingScreenBehaviour::Timed;
		MinimumDisplayTime = 0.25f;
	}
};

/**
 * @brief Records how many times a sentinel actor's EndPlay fired and with which reason.
 */
struct FLimenTravelActorProbe
{
	/** @brief Number of EndPlay calls observed. */
	int32 Ends = 0;
	/** @brief Reason reported by the most recent EndPlay call. */
	EEndPlayReason::Type Reason = EEndPlayReason::Destroyed;
};

/**
 * @brief Sentinel actor spawned in the running world to verify old-world cleanup during travel.
 */
UCLASS(Transient)
class ALimenTravelSentinel : public AActor
{
	GENERATED_BODY()
public:
	/** @brief Probe recording EndPlay calls; assigned by the test before travel. */
	TSharedPtr<FLimenTravelActorProbe> Probe;
protected:
	/** @brief Records the EndPlay call in the probe, then delegates to Super. */
	virtual void EndPlay(const EEndPlayReason::Type Reason) override
	{
		if (Probe.IsValid()) { ++Probe->Ends; Probe->Reason = Reason; }
		Super::EndPlay(Reason);
	}
};