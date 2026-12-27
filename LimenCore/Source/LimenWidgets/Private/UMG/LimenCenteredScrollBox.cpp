// Copyright FaceSoftware. All Rights Reserved.


#include "UMG/LimenCenteredScrollBox.h"

#include "Widgets/Layout/SScrollBox.h"


TSharedRef<SWidget> ULimenCenteredScrollBox::RebuildWidget()
{
	return SNew(SScrollBox);
}
