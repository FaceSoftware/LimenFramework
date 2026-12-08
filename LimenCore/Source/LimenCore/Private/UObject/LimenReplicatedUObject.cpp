// Fill out your copyright notice in the Description page of Project Settings.

/** @brief Implementation of ULimenReplicatedUObject networking overrides. */

#include "UObject/LimenReplicatedUObject.h"


ULimenReplicatedUObject::ULimenReplicatedUObject()
{
}

bool ULimenReplicatedUObject::IsSupportedForNetworking() const
{
	// return Super::IsSupportedForNetworking();
	return true;
}

int32 ULimenReplicatedUObject::GetFunctionCallspace(UFunction* Function, FFrame* Stack)
{
	// return Super::GetFunctionCallspace(Function, Stack);

	if (Function->FunctionFlags & FUNC_Static || !(Function->FunctionFlags & FUNC_Net))
	{
		return FunctionCallspace::Local;
	}

	if (AActor* ProxyActor = GetNetworkProxyActor())
	{
		// Let the proxy Actor (which has full NetDriver, Role, and Owner connection context) evaluate callspace
		return ProxyActor->GetFunctionCallspace(Function, Stack);
	}

	return FunctionCallspace::Local;
}

bool ULimenReplicatedUObject::CallRemoteFunction(UFunction* Function, void* Parameters, FOutParmRec* OutParms, FFrame* Stack)
{
	// return Super::CallRemoteFunction(Function, Parameters, OutParms, Stack);

	if (!Function)
	{
		return false;
	}
	
	AActor* ProxyActor = GetNetworkProxyActor();
	if (!ProxyActor)
	{
		return false;
	}

	UNetDriver* NetDriver = ProxyActor->GetNetDriver();
	if (!NetDriver)
	{
		return false;
	}

	NetDriver->ProcessRemoteFunction(ProxyActor, Function, Parameters, OutParms, Stack, this);
	return true;
}

AActor* ULimenReplicatedUObject::GetNetworkProxyActor() const
{
	if (!NetworkProxyActor.IsValid())
	{
		NetworkProxyActor = GetTypedOuter<AActor>();
	}
	return NetworkProxyActor.Get();
}
