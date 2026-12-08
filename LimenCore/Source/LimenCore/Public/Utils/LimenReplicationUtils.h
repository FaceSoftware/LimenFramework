// Copyright FaceSoftware. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "LimenUtils.h"

class ULimenReplicatedUObject;
/**
 * @brief Helpers for owner resolution and net-role checks used by network prediction code.
 */
namespace Limen::Replication
{
	/**
	 * @brief Resolves the actor that owns the replication context of the given object.
	 * @tparam T Object type: an AActor, a UActorComponent or a ULimenReplicatedUObject.
	 * @param InObject Object to resolve; may be null.
	 * @return The owning actor, or nullptr if the object is null or the type is unsupported.
	 */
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

	/**
	 * @brief Checks whether the object's owner is an autonomous proxy.
	 * @tparam T Object type supported by GetOwnerActor.
	 * @param InObject Object to check; may be null.
	 * @return True if the owner exists and has ROLE_AutonomousProxy.
	 */
	template<typename T>
	FORCEINLINE static bool IsAutonomousProxy(const T* InObject)
	{
		const AActor* Owner = GetOwnerActor(InObject);
		return Owner && Owner->GetLocalRole() == ROLE_AutonomousProxy;
	}

	/**
	 * @brief Checks whether the object's owner is the server or an autonomous proxy.
	 * @tparam T Object type supported by GetOwnerActor.
	 * @param InObject Object to check; may be null.
	 * @return True if the owner has ROLE_Authority or ROLE_AutonomousProxy.
	 */
	template<typename T>
	FORCEINLINE static bool IsServerOrAutonomous(const T* InObject)
	{
		const AActor* Owner = GetOwnerActor(InObject);
		if (!Owner) { return false; }

		const ENetRole Role = Owner->GetLocalRole();
		return (Role == ROLE_Authority || Role == ROLE_AutonomousProxy);
	}
	
	/**
	 * @brief Checks whether a server RPC should be sent for the object.
	 * @tparam T Object type supported by GetOwnerActor.
	 * @param InObject Object to check; may be null.
	 * @return True if the owner exists and is not the authority.
	 */
	template<typename T>
	FORCEINLINE static bool ShouldCallServerRPC(const T* InObject)
	{
		const AActor* Owner = GetOwnerActor(InObject);		
		return Owner ? Owner->GetLocalRole() != ROLE_Authority : false;
	}
	
	/**
	 * @brief Checks whether network prediction should run for the object.
	 * @tparam T Object type supported by GetOwnerActor.
	 * @param InObject Object to check; may be null.
	 * @return True if the owner is an autonomous proxy (ROLE_AutonomousProxy implies no authority).
	 */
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
