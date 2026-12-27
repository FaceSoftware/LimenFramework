// Copyright Face Software. All Rights Reserved.


#include "Archives/LimenArchive.h"

#include "UMG/LimenArchiveDisplayWidget.h"


ULimenArchive::ULimenArchive()
{
	bHasBeenRead = false;
}

bool ULimenArchive::HasBeenRead() const
{
	return bHasBeenRead;
}

void ULimenArchive::SetHasBeenRead()
{
	bHasBeenRead = true;
	OnArchiveRead.Broadcast();
}

const TArray<FText>& ULimenArchive::GetParagraphs() const
{
	return Paragraphs;
}

const FText& ULimenArchive::GetFullText() const
{
	if (!FullArchiveText.IsSet())
	{
		TArray<FText> Parts = Paragraphs;
		if (!Parts.IsEmpty())
		{
			Parts.Add(FText::GetEmpty());
		}

		FullArchiveText = FText::Join(INVTEXT("\n\n"), Parts);
	}

	return FullArchiveText.GetValue();
}

UTexture* ULimenArchive::GetImage() const
{
	return ImageTexture.LoadSynchronous();
}

TSubclassOf<ULimenArchiveDisplayWidget> ULimenArchive::GetDisplayWidgetClass() const
{
	return DisplayWidgetClass.LoadSynchronous();
}
