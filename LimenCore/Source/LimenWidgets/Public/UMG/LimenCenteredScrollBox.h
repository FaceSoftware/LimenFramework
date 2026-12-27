// Copyright FaceSoftware. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "LimenCenteredScrollBox.generated.h"

/** UMG widget intended to display scrollable content centered horizontally; it currently only renders an empty scroll box. */
UCLASS()
class LIMENWIDGETS_API ULimenCenteredScrollBox : public UWidget
{
	GENERATED_BODY()

public:
protected:
	/** Builds an empty scroll box; slots and centering are not implemented. */
	virtual TSharedRef<SWidget> RebuildWidget() override;
private:
};
