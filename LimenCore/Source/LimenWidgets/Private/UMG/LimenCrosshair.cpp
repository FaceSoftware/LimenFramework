// Copyright FaceSoftware. All Rights Reserved.


#include "UMG/LimenCrosshair.h"

#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SOverlay.h"


/** Applies the configured style parameters to the Slate crosshair. */
void SLimenCrosshair::Construct(const FArguments& InArgs)
{
	Style = InArgs._StyleParams.Get();
}

/** Returns the crosshair's desired square size. */
FVector2D SLimenCrosshair::ComputeDesiredSize(float) const
{
	return FVector2D(Style.CrosshairLength);
}

/** Draws the crosshair arms and optional center dot. */
int32 SLimenCrosshair::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
							   const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId,
							   const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const bool bEnabled = ShouldBeEnabled(bParentEnabled);
	const ESlateDrawEffect DrawEffects = bEnabled ? ESlateDrawEffect::None : ESlateDrawEffect::DisabledEffect;

	const FVector2D WidgetSize = AllottedGeometry.GetLocalSize();
	const FVector2D Center = WidgetSize * 0.5f;

	const float L  = Style.CrosshairLength;
	const float T  = Style.CrosshairThickness;
	const float G  = Style.CrosshairGap;
	const float LineLength = (L - G) * 0.5;

	// Colors respect parent/widget opacity tints
	const FLinearColor Tint = Style.CrosshairColor * InWidgetStyle.GetColorAndOpacityTint();
	const FLinearColor ArmTint = Tint * Style.CrosshairBrush.GetTint(InWidgetStyle);
	const FLinearColor DotTint = Tint * Style.CenterDotBrush.GetTint(InWidgetStyle);

	/** Draws a tinted rectangle at the requested position and layer. */
	auto DrawRect = [&](const FVector2D& Pos, const FVector2D& RectSize, const FSlateBrush* Brush, const FLinearColor& Color, int32 Z)
	{
		FSlateDrawElement::MakeBox(
			OutDrawElements, Z,
			AllottedGeometry.ToPaintGeometry(RectSize, FSlateLayoutTransform(Pos)),
			Brush, DrawEffects, Color
		);
	};

	// Top Line
	{
		const FVector2D Size(Style.CrosshairThickness, LineLength);
		const FVector2D Pos(Center.X - T * 0.5f, 0.f);
		if (!Size.IsZero() && !Size.ContainsNaN()) DrawRect(Pos, Size, &Style.CrosshairBrush, ArmTint, LayerId);
	}

	// Bottom Line
	{
		const FVector2D Size(Style.CrosshairThickness, LineLength);
		const FVector2D Pos(Center.X - T * 0.5f, WidgetSize.Y - LineLength);
		if (!Size.IsZero() && !Size.ContainsNaN()) DrawRect(Pos, Size, &Style.CrosshairBrush, ArmTint, LayerId);
	}

	// Left Line
	{
		const FVector2D Size(LineLength, Style.CrosshairThickness);
		const FVector2D Pos(0.f, Center.Y - T * 0.5f);
		if (!Size.IsZero() && !Size.ContainsNaN()) DrawRect(Pos, Size, &Style.CrosshairBrush, ArmTint, LayerId);
	}

	// Right Line
	{
		const FVector2D Size(LineLength, Style.CrosshairThickness);
		const FVector2D Pos(WidgetSize.X - LineLength, Center.Y - T * 0.5f);
		if (!Size.IsZero() && !Size.ContainsNaN()) DrawRect(Pos, Size, &Style.CrosshairBrush, ArmTint, LayerId);
	}

	// CenterDot
	if (Style.bCenterDot)
	{
		const FVector2D Size(Style.CrosshairThickness, Style.CrosshairThickness);
		const FVector2D Pos(Center.X - T * 0.5f, Center.Y - T * 0.5f);
		if (!Size.IsZero() && !Size.ContainsNaN()) DrawRect(Pos, Size, &Style.CenterDotBrush, DotTint, LayerId);
	}

	return LayerId + 1;
}

/** Initializes the crosshair widget. */
ULimenCrosshair::ULimenCrosshair()
{
}

/** Rebuilds the Slate crosshair using the configured style parameters. */
TSharedRef<SWidget> ULimenCrosshair::RebuildWidget()
{
	return SNew(SLimenCrosshair).StyleParams(CrosshairStyleParameters);
}
