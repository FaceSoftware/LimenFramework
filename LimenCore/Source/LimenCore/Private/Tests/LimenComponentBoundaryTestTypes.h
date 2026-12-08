// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/LimenCommandComponent.h"
#include "Components/LimenGridSpawner.h"
#include "GameFramework/Actor.h"
#include "LimenComponentBoundaryTestTypes.generated.h"

/** @brief Bare actor used as a grid node placeholder in component boundary tests. */
UCLASS(Transient)
class ALimenComponentGridNode : public AActor
{
	GENERATED_BODY()
};

/**
 * @brief Test probe that records command requests dispatched by ULimenCommandComponent.
 */
UCLASS(Transient)
class ULimenComponentCommandProbe : public UObject
{
	GENERATED_BODY()
public:
	/** @brief Total number of command requests received. */
	int32 Calls = 0;
	/** @brief Name of the most recently requested command. */
	FName LastCommand;
	/** @brief Arguments of the most recently requested command. */
	TArray<FName> LastArguments;
	/** @brief Requestor of the most recent command, if any. */
	TWeakObjectPtr<UObject> LastRequestor;
	/** @brief Records a command request for later assertions. */
	UFUNCTION()
	void Requested(const FName& Command, const TArray<FName>& Args, UObject* Requestor)
	{
		++Calls; LastCommand = Command; LastArguments = Args; LastRequestor = Requestor;
	}
};

/**
 * @brief Test-only grid spawner exposing configuration and node access helpers.
 */
UCLASS(Transient)
class ULimenComponentTestGrid : public ULimenGridSpawner
{
	GENERATED_BODY()
public:
	/** @brief Sets the grid dimensions and node actor class. */
	void Configure(int32 X, int32 Y, TSubclassOf<AActor> Class) { GridX = X; GridY = Y; GridNodeActorClass = Class; }
	/** @brief Returns the node component at the given coordinate, or nullptr if out of bounds. */
	UChildActorComponent* Node(int32 X, int32 Y) const { return GetNodeByCoordinate(FIntVector2(X, Y)); }
	/** @brief Returns all spawned node components. */
	TArray<UChildActorComponent*> Nodes() const { return GetNodes(); }
};