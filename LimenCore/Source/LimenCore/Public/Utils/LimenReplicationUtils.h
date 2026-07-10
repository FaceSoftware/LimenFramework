// Copyright FaceSoftware. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

class ULimenReplicatedUObject;
/**
 * 
 */
class LIMENCORE_API FLimenReplicationUtils
{
public:
	template<typename T>
	FORCEINLINE static bool ShouldCallServerRPC(const T* InObject)
	{
		if (!InObject) return false;

		const AActor* Owner = nullptr;
		if constexpr (TIsDerivedFrom<T, AActor>::Value)
		{
			Owner = InObject;
		}
		else if constexpr (TIsDerivedFrom<T, UActorComponent>::Value)
		{
			Owner = InObject->GetOwner();
		}
		else if constexpr (TIsDerivedFrom<T, ULimenReplicatedUObject>::Value)
		{
			Owner = InObject->GetNetworkProxyActor();
		}
		else
		{
			static_assert(false);
		}
		
		return Owner ? Owner->GetLocalRole() != ROLE_Authority : false;
	}
	template<typename T>
	FORCEINLINE static bool ShouldPerformNetworkPrediction(const T* InObject)
	{
		if (!InObject) return false;

		const AActor* Owner = nullptr;
		if constexpr (TIsDerivedFrom<T, AActor>::Value)
		{
			Owner = InObject;
		}
		else if constexpr (TIsDerivedFrom<T, UActorComponent>::Value)
		{
			Owner = InObject->GetOwner();
		}
		else if constexpr (TIsDerivedFrom<T, ULimenReplicatedUObject>::Value)
		{
			Owner = InObject->GetNetworkProxyActor();
		}
		else
		{
			static_assert(false);
		}
		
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
	AgnosticFunction; \
	if (FLimenReplicationUtils::ShouldPerformNetworkPrediction(this)) \
	{ \
		ServerRPCFunction; \
	} \
