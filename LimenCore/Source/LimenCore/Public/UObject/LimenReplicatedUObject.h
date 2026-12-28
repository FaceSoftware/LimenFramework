// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "LimenReplicatedUObject.generated.h"

class AActor;


/**
 * @brief UObject with networking support for remote function calls.
 *
 * Overrides base UObject methods to route network function calls through
 * a proxy actor and expose the object to the replication system.
 */
UCLASS()
class LIMENCORE_API ULimenReplicatedUObject : public UObject
{
	GENERATED_BODY()
	
public:
	/** @brief Default constructor. */
	ULimenReplicatedUObject();
	/** @brief Always reports the object as supported for networking. */
	virtual bool IsSupportedForNetworking() const override;
	/** @brief Resolves the callspace of net functions through the proxy actor's connection context. */
	virtual int32 GetFunctionCallspace(UFunction* Function, FFrame* Stack) override;
	/** @brief Sends a remote function call through the proxy actor's net driver. */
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
	/** @brief Cached weak reference to the actor providing this object's network context. */
	mutable TWeakObjectPtr<AActor> NetworkProxyActor;
};
