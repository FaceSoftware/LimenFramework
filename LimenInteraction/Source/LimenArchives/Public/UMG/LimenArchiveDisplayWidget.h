// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/LimenWidget.h"
#include "LimenArchiveDisplayWidget.generated.h"

class UWidgetSwitcher;
class ULimenArchive;

/** Base widget for displaying a selected archive entry. */
UCLASS()
class LIMENARCHIVES_API ULimenArchiveDisplayWidget : public ULimenWidget
{
	GENERATED_BODY()

public:
	
protected:
	/** Archive supplied to this widget when it is created. */
	UPROPERTY(BlueprintReadOnly, meta=(ExposeOnSpawn))
	TObjectPtr<ULimenArchive> Archive;

private:
};
