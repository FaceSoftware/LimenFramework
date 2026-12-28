// Copyright FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/WidgetInteractionComponent.h"
#include "LimenWidgetInteractionComponent.generated.h"


/**
 * @brief Widget interaction component with Limen-specific activation and pointer key handling.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LIMENCORE_API ULimenWidgetInteractionComponent : public UWidgetInteractionComponent
{
	GENERATED_BODY()

public:
	/** @brief Sets default widget interaction configuration values. */
	ULimenWidgetInteractionComponent();
	/** @brief Activates the component and its underlying widget interaction behavior. */
	virtual void Activate(bool bReset = false) override;
	/** @brief Deactivates the component and stops widget interaction. */
	virtual void Deactivate() override;

	/**
	 * @brief Handles a pointer key press, forwarding it to the widget interaction logic.
	 * @param Key The key that was pressed.
	 */
	virtual void PressPointerKey(FKey Key) override;

protected:

private:
};
