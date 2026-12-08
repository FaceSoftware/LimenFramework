// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "LimenHoldComponent.generated.h"


class ILimenHoldableItem;

/** Current and previous held actors replicated to clients. */
USTRUCT()
struct FLimenItemHoldComponent_ReplicatedData
{
	GENERATED_BODY()

	/** Actor currently held, if any. */
	UPROPERTY()
	TObjectPtr<AActor> Current;
	/** Actor held before the current one. */
	UPROPERTY()
	TObjectPtr<AActor> Previous;
};

/** Actor component for holding and replicating a held item. */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LIMENINTERACTION_API ULimenHoldComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	DECLARE_MULTICAST_DELEGATE_TwoParams(FActorChanged, AActor* /* Old */, AActor* /* New */);
	/** Broadcast when the held actor changes, with the old and new actors. */
	FActorChanged OnItemChanged;

	/** Creates a hold component. */
	ULimenHoldComponent();
	/** Registers held-item state for replication. */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	
	/** Begins holding the specified actor. */
	UFUNCTION(BlueprintCallable, Category="Limen|Interaction")
	void Hold(AActor* InActor);
	/** Stops holding the current actor, if any. */
	UFUNCTION(BlueprintCallable, Category="Limen|Interaction")
	void StopHolding();
	/** Returns whether an actor is currently held. */
	UFUNCTION(BlueprintCallable, Category="Limen|Interaction")
	bool IsHoldingSomething() const;

	/** Returns whether the held actor can be cast to the requested actor type. */
	template<typename T>
	FORCEINLINE bool IsHoldingSomething() const
	{
		if (!IsHoldingSomething()) return false;
		return GetActor<T>() != nullptr;
	}

	/** Returns the currently held actor, or null if none is held. */
	UFUNCTION(BlueprintCallable, Category="Limen|Interaction")
	AActor* GetActor() const;

	/** Returns the held actor cast to the requested type, or null if it is not that type. */
	template<typename T>
	FORCEINLINE T* GetActor() const
	{
		static_assert(TIsDerivedFrom<T, AActor>::Value);
		return Cast<T>(GetActor());
	}
	
	/** Returns the held actor as the requested interface. */
	template<typename I>
	FORCEINLINE TScriptInterface<I> GetInterface() const
	{
		static_assert(!TIsDerivedFrom<I, UObject>::Value, "T must be the actual interface class 'IInterface', not 'UInterface'");
		return TScriptInterface<I>(GetActor());
	}
	/** Returns the held actor cast to the requested type, asserting if the cast fails. */
	template<typename T>
	FORCEINLINE T* GetActorChecked() const
	{
		static_assert(TIsDerivedFrom<T, AActor>::Value);
		return CastChecked<T>(GetActor());
	}

private:
	/** Replicated current and previous held-actor data. */
	UPROPERTY(ReplicatedUsing=OnRep_WeaponData)
	FLimenItemHoldComponent_ReplicatedData WeaponData;

	/** Applies a replicated held-item change. */
	UFUNCTION()
	void OnRep_WeaponData(const FLimenItemHoldComponent_ReplicatedData& OldWeaponData);
	
	/** Server endpoint for beginning to hold an item. */
	UFUNCTION(Server, Reliable)
	void Server_Hold(AActor* InItem);
	/** Server endpoint for stopping holding an item. */
	UFUNCTION(Server, Reliable)
	void Server_StopHolding();
	
	/** Performs hold-state changes without authority-specific dispatch. */
	void Agnostic_Hold(AActor* InItem);
	/** Performs stop-holding changes without authority-specific dispatch. */
	void Agnostic_StopHolding();
};
