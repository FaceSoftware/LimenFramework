// Copyright © FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Triggers/LimenTrigger.h"
#include "LimenHintTrigger.generated.h"

class ULimenHintWidget;
class ULimenHint;

UCLASS()
class LIMENHINTS_API ALimenHintTrigger : public ALimenTrigger
{
	GENERATED_BODY()

public:
	/** @brief Resolves the configured hint and registers its overlap callback. */
	virtual void BeginPlay() override;
	/** @brief Releases the hint instance when the trigger leaves play. */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

protected:
	/** Hint class instantiated when this trigger is activated. */
	UPROPERTY(EditAnywhere)
	TSoftClassPtr<ULimenHint> HintClass;
	/** Widget class used to display the instantiated hint. */
	UPROPERTY(EditAnywhere)
	TSoftClassPtr<ULimenHintWidget> HintWidgetClass;

	/** @brief Displays the configured hint when an eligible actor overlaps the trigger. */
	virtual void ComponentBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
									   UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
									   const FHitResult& SweepResult) override;

	/** @brief Returns the hint instance, optionally casting it to a derived hint type. */
	template<typename T = ULimenHint>
	ULimenHint* GetHintInstance() const
	{
		if constexpr (std::is_same_v<T, ULimenHint>)
		{
			return HintInstance.Get();
		}
		else
		{
			return Cast<T>(HintInstance.Get());
		}
	}
private:
	/** Strong reference retaining the hint instance used by this trigger. */
	TStrongObjectPtr<ULimenHint> HintInstance;
};
