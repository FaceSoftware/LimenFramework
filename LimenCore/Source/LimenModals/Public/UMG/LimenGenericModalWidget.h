// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/LimenWidget.h"
#include "LimenGenericModalWidget.generated.h"


class ULimenGenericModalWidget;

/** @brief Text parameters used to initialize a generic modal widget. */
USTRUCT(BlueprintType)
struct LIMENMODALS_API FModalParams
{
	GENERATED_BODY()

	/** @brief Constructs default modal parameters. */
	FModalParams() = default;
	/** @brief Constructs parameters from invariant title and content strings. */
	FModalParams(const FString& InTitle, const FString& InContent);
	/** @brief Constructs parameters from localized title and content text. */
	FModalParams(const FText& InTitle, const FText& InContent);

	/** @brief Modal title shown to the user. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText Title = FText::AsCultureInvariant(TEXT("ModalTitle"));
	/** @brief Main content shown in the modal. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText Content = FText::AsCultureInvariant(TEXT("ModalContent"));
};

/** @brief Abstract widget base for displaying modal content and reporting user responses. */
UCLASS(Abstract)
class LIMENMODALS_API ULimenGenericModalWidget : public ULimenWidget
{
	GENERATED_BODY()

public:
	/** @brief Response delegate carrying the modal widget and whether it was accepted. */
	DECLARE_MULTICAST_DELEGATE_TwoParams(FModalDelegate, ULimenGenericModalWidget* /* ModalWidget */, bool /* bAccepted */);
	/** Notifies listeners when this modal is dismissed. */
	FModalDelegate OnModalResponseReceived;

	/** @brief Constructs the modal widget. */
	explicit ULimenGenericModalWidget(const FObjectInitializer& InObjectInitializer = FObjectInitializer::Get());
	/** @brief Stores parameters and invokes the subclass update hook. */
	void SetParams(const FModalParams& InParams);

protected:
	/** Parameters most recently supplied to this widget. */
	UPROPERTY(BlueprintReadOnly)
	FModalParams ModalParams;
	
	/** @brief Broadcasts the user's response and dismisses the modal. */
	UFUNCTION(BlueprintCallable, Category="Limen|Modals", meta=(BlueprintProtected="true"))
	void ModalDismissed(const bool bAccepted);
	
	/** @brief Updates subclass-specific content after modal parameters change. */
	virtual void ModalParamsUpdated(const FModalParams& InModalParams) {}

	/** @brief Blueprint event fired after modal parameters change. */
	UFUNCTION(BlueprintImplementableEvent, Category="Limen|Modals", meta=(DisplayName="Modal Params Updated"))
	void K2_ModalParamsUpdated(const FModalParams& InModalParams);
};
