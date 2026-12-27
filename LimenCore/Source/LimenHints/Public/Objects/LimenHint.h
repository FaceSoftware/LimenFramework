// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Templates/SubclassOf.h"
#include "UObject/Object.h"
#include "LimenHint.generated.h"

class ULimenHintWidget;
class ALimenHintsManager;

DECLARE_MULTICAST_DELEGATE(FHintDelegate)

/**
 * @brief Base class for an individually managed, displayable gameplay hint.
 */
UCLASS(Abstract, Blueprintable, BlueprintType)
class LIMENHINTS_API ULimenHint : public UObject
{
	GENERATED_BODY()

public:
	/** @brief Broadcast when this hint is dismissed. */
	FHintDelegate OnHintDismissed;

	/** @brief Creates a hint in its disabled, not-yet-shown state. */
	ULimenHint();

	/** @brief Sets the widget class used to render this hint. */
	void SetHintWidgetClass(const TSubclassOf<ULimenHintWidget>& InClass);
	
	/** @brief Initializes the hint and its widget. */
	void Initialize();
	/** @brief Enables the hint and allows it to be shown. */
	void Enable();
	/** @brief Disables and hides the hint. */
	void Disable();
	/** @brief Removes the widget from its parent and releases it without broadcasting OnHintDismissed. */
	void ReleaseWidget();

	/** @brief Returns whether this hint has previously been visible. */
	bool HasEverBeenVisible() const;

	/** @brief Returns the widget instance associated with this hint. */
	ULimenHintWidget* GetHintWidget() const;
	
protected:
	/** Supplies the title and body text displayed by this hint. */
	virtual void SetHintText(FText& OutTitle, FText& OutBody);

	/** Performs setup before the hint widget is prepared. */
	virtual void PreSetup();
	/** Configures the widget for showing this hint. */
	virtual void SetupShowHint();
	/** Configures the widget for hiding this hint. */
	virtual void SetupHideHint();

	/** Makes the hint visible using its configured widget. */
	void ShowHint();
	/** Hides the hint using its configured widget. */
	void HideHint();
	
private:
	/** Widget instance used to display this hint. */
	UPROPERTY()
	TObjectPtr<ULimenHintWidget> HintWidgetInstance;
	/** Widget class instantiated to display this hint. */
	UPROPERTY()
	TSubclassOf<ULimenHintWidget> HintWidgetClass;

	/** Whether the hint is currently enabled. */
	bool bIsEnabled;
	/** Whether a show attempt has already occurred. */
	bool bHasTriedToShowHint;
	/** Whether the hint widget has actually been shown. */
	bool bHasBeenVisible;

	/** Hides the hint and optionally releases its widget instance. */
	void HideHintInternal(const bool bReleaseWidget);
};
