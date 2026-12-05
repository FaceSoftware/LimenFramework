// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/LimenCommandComponent.h"
#include "Components/LimenGridSpawner.h"
#include "GameFramework/Actor.h"
#include "LimenComponentBoundaryTestTypes.generated.h"

UCLASS(Transient)
class ALimenComponentGridNode : public AActor
{
	GENERATED_BODY()
};

UCLASS(Transient)
class ULimenComponentCommandProbe : public UObject
{
	GENERATED_BODY()
public:
	int32 Calls = 0;
	FName LastCommand;
	TArray<FName> LastArguments;
	TWeakObjectPtr<UObject> LastRequestor;
	UFUNCTION()
	void Requested(const FName& Command, const TArray<FName>& Args, UObject* Requestor)
	{
		++Calls; LastCommand = Command; LastArguments = Args; LastRequestor = Requestor;
	}
};

UCLASS(Transient)
class ULimenComponentTestGrid : public ULimenGridSpawner
{
	GENERATED_BODY()
public:
	void Configure(int32 X, int32 Y, TSubclassOf<AActor> Class) { GridX = X; GridY = Y; GridNodeActorClass = Class; }
	UChildActorComponent* Node(int32 X, int32 Y) const { return GetNodeByCoordinate(FIntVector2(X, Y)); }
	TArray<UChildActorComponent*> Nodes() const { return GetNodes(); }
};