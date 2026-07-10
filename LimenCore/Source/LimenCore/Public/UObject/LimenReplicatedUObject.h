// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "LimenReplicatedUObject.generated.h"

class AActor;


/**
 * 
 */
UCLASS()
class LIMENCORE_API ULimenReplicatedUObject : public UObject
{
	GENERATED_BODY()
	
public:
	virtual bool IsSupportedForNetworking() const override;
	virtual int32 GetFunctionCallspace(UFunction* Function, FFrame* Stack) override;
	virtual bool CallRemoteFunction(UFunction* Function, void* Parameters, FOutParmRec* OutParms, FFrame* Stack) override;
	
	FORCEINLINE AActor* GetNetworkProxyActor() const { return NetworkProxyActor.Get(); }
	FORCEINLINE void SetNetworkProxyActor(AActor* InOwner) { NetworkProxyActor = InOwner; }
	
protected:
	
private:
	TWeakObjectPtr<AActor> NetworkProxyActor;
};
