// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "LimenInteractablePromptComponent.generated.h"


/** Actor component that stores and broadcasts the prompt for an interactable. */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LIMENINTERACTION_API ULimenInteractablePromptComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Broadcast when the displayed interaction prompt changes. */
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FInteractablePrompt, const FText&, Prompt);
	UPROPERTY(BlueprintAssignable)
	FInteractablePrompt OnPromptChanged;	

	/** Creates a prompt component with its default prompt text. */
	ULimenInteractablePromptComponent();

	/** Returns the currently configured interaction prompt. */
	const FText& GetPromptText() const;
	/** Sets the prompt text and notifies listeners when it changes. */
	UFUNCTION(BlueprintCallable)
	void SetPromptText(const FText& NewPrompt);

protected:
	/** Text presented to users while this actor is an interaction target. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText InteractionPrompt;

private:
};
