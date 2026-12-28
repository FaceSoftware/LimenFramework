// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "LimenWidgets/Public/Widgets/LimenWidget.h"
#include "LimenHintWidget.generated.h"

/**
 * @brief Widget that presents a hint title and body.
 */
UCLASS()
class LIMENHINTS_API ULimenHintWidget : public ULimenWidget
{
	GENERATED_BODY()

public:
	/** @brief Updates the title and body displayed by the widget. */
	void SetHintText(const FText& InTitle, const FText& InText);

protected:
	UPROPERTY(BlueprintReadOnly)
	FText Title;
	UPROPERTY(BlueprintReadOnly)
	FText Text;
};
