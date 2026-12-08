// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DamageTypes/LimenDamageType.h"
#include "LimenDamageComponent.generated.h"

class ULimenDamageType;
class AController;


/** Captures the source, type, and parameters for an active damage application. */
USTRUCT(BlueprintType)
struct FDamageInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	TWeakObjectPtr<AController> Instigator; ///< Controller credited with applying the damage.
	UPROPERTY(BlueprintReadOnly)
	TWeakObjectPtr<AActor> Causer; ///< Actor that directly caused the damage.
	UPROPERTY(BlueprintReadOnly)
	TSubclassOf<ULimenDamageType> DamageTypeClass; ///< Class used to create and evaluate the damage type.
	UPROPERTY(BlueprintReadOnly)
	FDamageParameters DamageParameters; ///< Impact and raw-damage data supplied for this application.

	TWeakObjectPtr<ULimenDamageType> DamageType; ///< Runtime damage-type instance while the application remains active.
};


/** Damage notification carrying the source, damage type, and processed parameters. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FLimenDamageEvent, AController*, Instigator,
	AActor*, Causer, TSubclassOf<ULimenDamageType>, DamageType, const FDamageInfo&, Damage);

/** Applies damage over time and broadcasts each received-damage event. */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LIMENWEAPONS_API ULimenDamageComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Broadcasts each processed damage update and its source information. */
	UPROPERTY(BlueprintAssignable)
	FLimenDamageEvent OnDamageReceived; ///< Broadcast for each damage update, including its source and parameters.

	/** Creates a component with damage processing enabled. */
	ULimenDamageComponent();
	/** Stops active damage processing when the component ends play. */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	/** Processes active damage applications and dispatches their updates. */
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Starts damage application by copying the supplied parameters. */
	virtual void ApplyDamage(AController* Instigator, AActor* Causer, const TSubclassOf<ULimenDamageType>& DamageType, const FDamageParameters& DamageParams);
	/** Starts damage application by moving the supplied parameters. */
	virtual void ApplyDamage(AController* Instigator, AActor* Causer, const TSubclassOf<ULimenDamageType>& DamageType, FDamageParameters&& DamageParams);
	/** Sets an object method used to calculate each damage tick. */
	template<typename T>
	void SetDamageCalculationFunction(T* Object,TMemFunPtrType<true, T, float(const FDamageParameters&, const ULimenDamageType*)>::Type Callback);
	/** Sets a custom calculation callback; an unset callback falls back to the raw damage value. */
	void SetDamageCalculationFunction(const TFunction<float(const FDamageParameters&, const ULimenDamageType*)>& InFunction);

protected:

private:
	bool bEndingPlay = false; ///< Prevents additional work while the component is ending play.
	TArray<FDamageInfo> ActiveDamageInfo; ///< Damage applications currently being processed.
	TFunction<float(const FDamageParameters&, const ULimenDamageType*)> DamageCalcFunc; ///< Optional per-tick damage override.
	TArray<TStrongObjectPtr<ULimenDamageType>> DamageInstances; ///< Keeps active damage-type objects alive.

	UFUNCTION(NetMulticast, Reliable)
	/** Broadcasts a processed damage update to all clients. */
	void Multicast_BroadcastDamageReceived(const FDamageInfo& Info);
};

template <typename T>
void ULimenDamageComponent::SetDamageCalculationFunction(T* Object,
	typename TMemFunPtrType<true, T, float(const FDamageParameters&, const ULimenDamageType*)>::Type Callback)
{
	if constexpr (TIsDerivedFrom<T, UObject>::Value)
	{
		DamageCalcFunc = [WeakObject = TWeakObjectPtr<T>(Object), Callback](const FDamageParameters& Params, const ULimenDamageType* Type)
		{
			if (T* ValidObject = WeakObject.Get()) { return (ValidObject->*Callback)(Params, Type); }
			return Params.DamageValue;
		};
	}
	else
	{
		DamageCalcFunc = [Object, Callback](const FDamageParameters& Params, const ULimenDamageType* Type)
		{
			return Object ? (Object->*Callback)(Params, Type) : Params.DamageValue;
		};
	}
}
