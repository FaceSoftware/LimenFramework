// Copyright FaceSoftware. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "LimenWidget.h"
#include "LimenChoiceWidget.generated.h"


/** Data identifying and labeling one selectable gameplay choice. */
USTRUCT(BlueprintType)
struct FGameplayChoiceData
{
	GENERATED_BODY()

	/** Identifier returned when this choice is selected. */
	UPROPERTY(BlueprintReadWrite)
	FName Id = NAME_None;
	/** Text presented to the user for this choice. */
	UPROPERTY(BlueprintReadWrite)
	FText DisplayName = FText();
};

/** Prompt and available choices for a gameplay choice screen. */
USTRUCT(BlueprintType)
struct FGameplayChoiceScreenData
{
	GENERATED_BODY()

	/** Choices available on this screen. */
	UPROPERTY(BlueprintReadWrite)
	TArray<FGameplayChoiceData> Choices;

	/** Prompt displayed above the available choices. */
	UPROPERTY(BlueprintReadWrite)
	FText ChoicePrompt = FText();
};

/** Reports the data for a selected gameplay choice. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FChoiceDelegate, const FGameplayChoiceData&, ChoiceData);

/** Widget that presents choices and reports the selected choice. */
UCLASS()
class LIMENWIDGETS_API ULimenChoiceWidget : public ULimenWidget
{
	GENERATED_BODY()

public:
	/** Broadcast when a choice is selected. */
	UPROPERTY(BlueprintAssignable)
	FChoiceDelegate OnChoiceSelected;

	/** Supplies the prompt and choices displayed by this widget. */
	UFUNCTION(BlueprintCallable)
	void SetChoicesData(const FGameplayChoiceScreenData& ChoiceData);

protected:
	/** Selects a choice and broadcasts it to listeners. */
	UFUNCTION(BlueprintCallable)
	void MakeChoice(const FGameplayChoiceData& ChoiceData);

	/** Blueprint event called when new choice data is received. */
	UFUNCTION(BlueprintImplementableEvent)
	void ChoiceDataReceived(const FGameplayChoiceScreenData& ChoiceData);

private:


};
