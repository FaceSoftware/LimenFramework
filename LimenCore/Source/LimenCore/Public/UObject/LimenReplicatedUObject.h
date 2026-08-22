// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "LimenReplicatedUObject.generated.h"

class AActor;


/**
 * ULimenReplicatedUObject
 *
 * This class represents a UObject with functionality designed for networking.
 * It overrides base UObject methods to provide support for network-based
 * function calls and access to a network proxy actor.
 */
UCLASS()
class LIMENCORE_API ULimenReplicatedUObject : public UObject
{
	GENERATED_BODY()
	
public:
	ULimenReplicatedUObject();
	virtual bool IsSupportedForNetworking() const override;
	virtual int32 GetFunctionCallspace(UFunction* Function, FFrame* Stack) override;
	virtual bool CallRemoteFunction(UFunction* Function, void* Parameters, FOutParmRec* OutParms, FFrame* Stack) override;

	/**
	 * @brief Retrieves the network proxy actor associated with this object.
	 *
	 * This method returns a reference to the network proxy actor if it exists.
	 * If the proxy actor is not yet valid, it attempts to find and cache it
	 * by getting the outer actor of the current object.
	 *
	 * @return A pointer to the network proxy actor, or nullptr if none is found.
	 */
	AActor* GetNetworkProxyActor() const;
	
protected:
	
private:
	mutable TWeakObjectPtr<AActor> NetworkProxyActor;
};
