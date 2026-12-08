// Copyright FaceSoftware. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "LimenCommandComponent.generated.h"


/** @brief Delegate broadcast when a command is requested; carries the command name, its arguments, and the requesting object. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FCommandRequest, const FName&, Command, const TArray<FName>&, Args, UObject*, Requestor);

/**
 * @brief Lightweight command bus component: broadcasts named commands with arguments to any listeners.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LIMENCORE_API ULimenCommandComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** @brief Broadcast when a command is requested; bind to this to react to commands. */
	UPROPERTY(BlueprintAssignable)
	FCommandRequest OnCommandRequested;

	/** @brief Default constructor. */
	ULimenCommandComponent();

	/**
	 * @brief Broadcasts the OnCommandRequested delegate with the given command and arguments.
	 * @param Command Name identifying the command to execute.
	 * @param Args Arguments passed along with the command.
	 * @param Requestor Object initiating the request, forwarded to listeners.
	 */
	UFUNCTION(BLueprintCallable)
	void ExecuteCommand(const FName& Command, const TArray<FName>& Args, UObject* Requestor);
	/**
	 * @brief Convenience overload of ExecuteCommand that wraps a single argument into an array.
	 * @param Command Name identifying the command to execute.
	 * @param Arg Single argument passed along with the command.
	 * @param Requestor Object initiating the request, forwarded to listeners.
	 */
	void ExecuteCommand(const FName& Command, const FName& Arg, UObject* Requestor);

protected:	
	
private:
};
