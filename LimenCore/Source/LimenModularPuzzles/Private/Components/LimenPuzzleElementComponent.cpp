// Copyright FaceSoftware. All Rights Reserved.


#include "Components/LimenPuzzleElementComponent.h"


/** @brief Initializes the element as inactive and disables component ticking. */
ULimenPuzzleElementComponent::ULimenPuzzleElementComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	bAutoActivate = false;

	ElementId = NAME_None;
}

/** @brief Checks that the element is not configured for automatic activation. */
void ULimenPuzzleElementComponent::BeginPlay()
{
	Super::BeginPlay();

	check(!bAutoActivate)
}

/** @brief Returns the identifier used to match this element to a puzzle definition. */
const FName& ULimenPuzzleElementComponent::GetElementId() const
{
	return ElementId;
}

/** @brief Assigns the identifier used to match this element to a puzzle definition. */
void ULimenPuzzleElementComponent::SetElementId(const FName& NewId)
{
	ElementId = NewId;
}
