// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameFramework/Actor.h"
#include "Interface/LimenAsyncInitializer.h"
#include "Objects/LimenLoadingScreenLiaison.h"
#include "Objects/LimenLoadingScreenParameters.h"
#include "LimenLevelTransitionTestTypes.generated.h"

/**
 * @brief Test actor implementing ILimenAsyncInitializer; reports bWorking and counts polls.
 */
UCLASS()
class ALimenTransitionTestInitializer : public AActor, public ILimenAsyncInitializer
{
	GENERATED_BODY()
public:
	/** @brief Whether this initializer reports itself as still working. */
	bool bWorking = true;
	/** @brief Number of times IsWorking_Implementation has been polled. */
	mutable int32 Polls = 0;
	/** @brief Returns bWorking and increments the poll counter. */
	virtual bool IsWorking_Implementation() const override { ++Polls; return bWorking; }
};

/**
 * @brief Test component implementing ILimenAsyncInitializer on an arbitrary actor.
 */
UCLASS()
class ULimenTransitionTestInitializerComponent : public UActorComponent, public ILimenAsyncInitializer
{
	GENERATED_BODY()
public:
	/** @brief Whether this initializer reports itself as still working. */
	bool bWorking = true;
	/** @brief Returns bWorking. */
	virtual bool IsWorking_Implementation() const override { return bWorking; }
};

/**
 * @brief Loading screen parameters fixture with no minimum display time.
 */
UCLASS()
class ULimenTransitionTestParameters : public ULimenLoadingScreenParameters
{
	GENERATED_BODY()
public:
	/** @brief Constructor; zeroes the minimum display time so tests are not timing-bound. */
	ULimenTransitionTestParameters() { MinimumDisplayTime = 0.f; }
};

/**
 * @brief Lyra-like liaison fixture that reports a test world and treats "active" as "has parameters".
 */
UCLASS()
class ULimenTransitionTestLiaison : public ULimenLyraLikeLoadingScreenLiaison
{
	GENERATED_BODY()
public:
	/** @brief World returned by the GetWorld override; set by tests. */
	UWorld* TestWorld = nullptr;
	/** @brief Returns TestWorld instead of resolving through the outer. */
	virtual UWorld* GetWorld() const override { return TestWorld; }
	/** @brief Reports active whenever loading screen parameters are set. */
	virtual bool IsLoadingScreenActive() const override { return GetCurrentLoadingScreenParameters() != nullptr; }
};