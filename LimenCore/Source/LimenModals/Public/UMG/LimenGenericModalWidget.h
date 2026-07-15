// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/LimenWidget.h"
#include "LimenGenericModalWidget.generated.h"


class ULimenGenericModalWidget;

USTRUCT(BlueprintType)
struct LIMENMODALS_API FModalParams
{
	GENERATED_BODY()

	FModalParams() = default;
	FModalParams(const FString& InTitle, const FString& InContent);
	FModalParams(const FText& InTitle, const FText& InContent);

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText Title = FText::AsCultureInvariant(TEXT("ModalTile"));
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText Content = FText::AsCultureInvariant(TEXT("ModalContent"));
};

/**
 * 
 */
UCLASS(Abstract)
class LIMENMODALS_API ULimenGenericModalWidget : public ULimenWidget
{
	GENERATED_BODY()

public:
	DECLARE_MULTICAST_DELEGATE_TwoParams(FModalDelegate, ULimenGenericModalWidget* /* ModalWidget */, bool /* bAccepted */);
	FModalDelegate OnModalResponseReceived;

	explicit ULimenGenericModalWidget(const FObjectInitializer& InObjectInitializer = FObjectInitializer::Get());
	void SetParams(const FModalParams& InParams);

protected:
	UPROPERTY(BlueprintReadOnly)
	FModalParams ModalParams;
	
	void ModalDismissed(const bool bAccepted);
	
	virtual void ModalParamsUpdated(const FModalParams& InModalParams) PURE_VIRTUAL(ULimenGenericModalWidget::ModalParamsUpdated)
};
