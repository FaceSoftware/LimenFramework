// Copyright FaceSoftware. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

class ULimenReplicatedUObject;
/**
 * 
 */
namespace Limen::Replication
{
	template<typename T>
	struct TAlwaysFalse : std::false_type {};
	
	template<typename T>
	FORCEINLINE static const AActor* GetOwnerActor(const T* InObject)
	{
		if (!InObject) { return nullptr; }

		if constexpr (TIsDerivedFrom<T, AActor>::Value)
		{
			return InObject;
		}
		else if constexpr (TIsDerivedFrom<T, UActorComponent>::Value)
		{
			return InObject->GetOwner();
		}
		else if constexpr (TIsDerivedFrom<T, ULimenReplicatedUObject>::Value)
		{
			return InObject->GetNetworkProxyActor();
		}
		else
		{
			static_assert(TAlwaysFalse<T>::value, "Unsupported type passed to Replication helper.");
			return nullptr;
		}
	}

	template<typename T>
	FORCEINLINE static bool IsAutonomousProxy(const T* InObject)
	{
		const AActor* Owner = GetOwnerActor(InObject);
		return Owner && Owner->GetLocalRole() == ROLE_AutonomousProxy;
	}

	template<typename T>
	FORCEINLINE static bool IsServerOrAutonomous(const T* InObject)
	{
		const AActor* Owner = GetOwnerActor(InObject);
		if (!Owner) { return false; }

		const ENetRole Role = Owner->GetLocalRole();
		return (Role == ROLE_Authority || Role == ROLE_AutonomousProxy);
	}
	
	template<typename T>
	FORCEINLINE static bool ShouldCallServerRPC(const T* InObject)
	{
		const AActor* Owner = GetOwnerActor(InObject);		
		return Owner ? Owner->GetLocalRole() != ROLE_Authority : false;
	}
	
	template<typename T>
	FORCEINLINE static bool ShouldPerformNetworkPrediction(const T* InObject)
	{
		const AActor* Owner = GetOwnerActor(InObject);		
	
		// Don't bother checking ShouldCallServerRPC because ROLE_AutonomousProxy implies no authority
		return Owner ? Owner->GetLocalRole() == ROLE_AutonomousProxy : false;
	}
};


/**
 * @brief This will always execute the AgnosticFunction.
 * The ServerRPCFunction will only execute on NM_Client.
 * @param AgnosticFunction The actual functionality to predict.
 * @param ServerRPCFunction The RPC wrapper for the AgnosticFunction
 */
#define NETWORK_PREDICTION(AgnosticFunction, ServerRPCFunction) \
	if (Limen::Replication::IsServerOrAutonomous(this)) \
	{ \
		AgnosticFunction; \
		if (Limen::Replication::IsAutonomousProxy(this)) \
		{ \
			ServerRPCFunction; \
		} \
	} \
