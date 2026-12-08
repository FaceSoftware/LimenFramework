// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/LimenGameMenuWidget.h"
#include "LimenObjectiveInventory.generated.h"

class ULimenObjectiveComponent;

/** @brief Base menu widget bound to an objective-tracking component. */
UCLASS(Abstract, Blueprintable)
class LIMENOBJECTIVES_API ULimenObjectiveInventory : public ULimenGameMenuWidget
{
	GENERATED_BODY()

public:
	/** @brief Binds this widget to an objective component and notifies Blueprint. */
	UFUNCTION(BlueprintCallable)
	void BindObjectiveComponent(ULimenObjectiveComponent* ObjectiveComponent);

protected:
	/** @brief Returns the objective component currently bound to this widget. */
	UFUNCTION(BlueprintCallable)
	ULimenObjectiveComponent* GetBoundObjectiveComponent() const;
	
	/** @brief Blueprint event fired after an objective component is bound. */
	UFUNCTION(BlueprintImplementableEvent)
	void OnObjectiveComponentBound(ULimenObjectiveComponent* ObjectiveComponent);

private:
	/** @brief Component currently supplying objectives to this widget. */
	UPROPERTY()
	TObjectPtr<ULimenObjectiveComponent> BoundObjectiveComponent;
};
