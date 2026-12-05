// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameFramework/Actor.h"
#include "Interface/LimenAsyncInitializer.h"
#include "Objects/LimenLoadingScreenLiaison.h"
#include "Objects/LimenLoadingScreenParameters.h"
#include "LimenLevelTransitionTestTypes.generated.h"

UCLASS()
class ALimenTransitionTestInitializer : public AActor, public ILimenAsyncInitializer
{
	GENERATED_BODY()
public:
	bool bWorking = true;
	mutable int32 Polls = 0;
	virtual bool IsWorking_Implementation() const override { ++Polls; return bWorking; }
};

UCLASS()
class ULimenTransitionTestInitializerComponent : public UActorComponent, public ILimenAsyncInitializer
{
	GENERATED_BODY()
public:
	bool bWorking = true;
	virtual bool IsWorking_Implementation() const override { return bWorking; }
};

UCLASS()
class ULimenTransitionTestParameters : public ULimenLoadingScreenParameters
{
	GENERATED_BODY()
public:
	ULimenTransitionTestParameters() { MinimumDisplayTime = 0.f; }
};

UCLASS()
class ULimenTransitionTestLiaison : public ULimenLyraLikeLoadingScreenLiaison
{
	GENERATED_BODY()
public:
	UWorld* TestWorld = nullptr;
	virtual UWorld* GetWorld() const override { return TestWorld; }
	virtual bool IsLoadingScreenActive() const override { return GetCurrentLoadingScreenParameters() != nullptr; }
};