// Copyright FaceSoftware. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "Widgets/SLeafWidget.h"
#include "LimenCrosshair.generated.h"

class SImage;

/** Editable appearance parameters for the Limen crosshair. */
USTRUCT(BlueprintType)
struct LIMENWIDGETS_API FCrosshairStyleParameters
{
	GENERATED_BODY()

	/** Initializes the brushes and default crosshair dimensions. */
	FCrosshairStyleParameters()
	{
		CrosshairColor = FColor::Green;
		CrosshairLength = 100.0f;
		CrosshairGap = 10.0f;
		CrosshairThickness = 8.0f;
		bCenterDot = false;

		CrosshairBrush.DrawAs = ESlateBrushDrawType::Type::Box;
		CrosshairBrush.ImageType = ESlateBrushImageType::NoImage;
		CrosshairBrush.ImageSize = FVector2D(1.0f, 1.0f);
		CrosshairBrush.Tiling = ESlateBrushTileType::Type::Both;
		CrosshairBrush.TintColor = FSlateColor(FColor::White);

		CenterDotBrush.DrawAs = ESlateBrushDrawType::Type::RoundedBox;
		CenterDotBrush.OutlineSettings.bUseBrushTransparency = true;
		CenterDotBrush.OutlineSettings.RoundingType = ESlateBrushRoundingType::HalfHeightRadius;
		CenterDotBrush.ImageType = ESlateBrushImageType::NoImage;
		CenterDotBrush.ImageSize = FVector2D(1.0f, 1.0f);
		CenterDotBrush.Tiling = ESlateBrushTileType::Type::Both;
		CenterDotBrush.TintColor = FSlateColor(FColor::White);
	}

	/** Tint applied to crosshair elements. */
	UPROPERTY(EditAnywhere, Category="Parameters")
	FLinearColor CrosshairColor;
	/** Length of each crosshair arm in Slate units. */
	UPROPERTY(EditAnywhere, Category="Parameters")
	float CrosshairLength;
	/** Distance between the crosshair center and its arms. */
	UPROPERTY(EditAnywhere, Category="Parameters")
	float CrosshairGap;
	/** Thickness of each crosshair arm. */
	UPROPERTY(EditAnywhere, Category="Parameters")
	float CrosshairThickness;
	/** Whether to draw the center dot. */
	UPROPERTY(EditAnywhere, Category="Parameters")
	bool bCenterDot;
	/** Brush used to draw the crosshair arms. */
	UPROPERTY(EditAnywhere, Category="Parameters")
	FSlateBrush CrosshairBrush;
	/** Brush used to draw the optional center dot. */
	UPROPERTY(EditAnywhere, Category="Parameters", meta=(EditCondition="bCenterDot", EditConditionHides="true"))
	FSlateBrush CenterDotBrush;
};

/** Slate leaf widget that paints a crosshair from style parameters. */
class LIMENWIDGETS_API SLimenCrosshair : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SLimenCrosshair) { }
		SLATE_ATTRIBUTE(FCrosshairStyleParameters, StyleParams)
	SLATE_END_ARGS()

	/** Initializes the crosshair using the supplied Slate arguments. */
	void Construct(const FArguments& InArgs);
	/** Returns the desired size of the crosshair. */
	virtual FVector2D ComputeDesiredSize(float) const override;
	/** Paints the crosshair arms and optional center dot. */
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

private:
	/** Current crosshair style supplied to this Slate widget. */
	FCrosshairStyleParameters Style;
};

/** UMG wrapper that exposes a configurable crosshair widget. */
UCLASS()
class LIMENWIDGETS_API ULimenCrosshair : public UWidget
{
	GENERATED_BODY()

public:
	/** Creates the widget with default crosshair parameters. */
	ULimenCrosshair();

protected:
	/** Style parameters used to configure the rendered crosshair. */
	UPROPERTY(EditAnywhere, Category="Crosshair")
	FCrosshairStyleParameters CrosshairStyleParameters;

	/** Creates the Slate crosshair representation. */
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	/** Slate image representing the top crosshair arm. */
	TSharedPtr<SImage> TopLine;
	/** Slate image representing the right crosshair arm. */
	TSharedPtr<SImage> RightLine;
	/** Slate image representing the bottom crosshair arm. */
	TSharedPtr<SImage> BottomLine;
	/** Slate image representing the left crosshair arm. */
	TSharedPtr<SImage> LeftLine;
	/** Slate image representing the optional center dot. */
	TSharedPtr<SImage> CenterDot;

};
