// Copyright FaceSoftware. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "LimenPuzzleElementComponent.generated.h"


/** @brief Identifiable puzzle element component discovered by a puzzle controller. */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LIMENMODULARPUZZLES_API ULimenPuzzleElementComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** @brief Creates the puzzle element component. */
	ULimenPuzzleElementComponent();
	/** @brief Validates the element's activation configuration at play start. */
	virtual void BeginPlay() override;

	/** @brief Returns this element's identifier in its puzzle definition. */
	UFUNCTION(BlueprintCallable)
	const FName& GetElementId() const;
	/** @brief Sets the identifier used to match this element to a puzzle definition. */
	UFUNCTION(BlueprintCallable)
	void SetElementId(const FName& NewId);

protected:
	/** @brief Identifier used by the puzzle graph to refer to this element. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FName ElementId;

private:
};
