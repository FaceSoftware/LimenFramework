// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Tickable.h"
#include "Engine/TimerHandle.h"
#include "LimenStorageItem.h"
#include "LimenAttributeBase.generated.h"


class UReplicationSystem;
class ULimenAbilityComponent;
DECLARE_MULTICAST_DELEGATE_TwoParams(FAttributeUpdate, class ULimenAttributeBase* /* Attribute */ , const float /* NewValue */);

/**
 * This class behaves as a meter,
 * normally used as health or stamina for a player.
 */
UCLASS()
class LIMENABILITYSYSTEM_API ULimenAttributeBase : public ULimenStorageItem, public FTickableGameObject
{
	GENERATED_BODY()

public:
	/**
	 * @brief Delegate fired when the attribute is empty.
	 */
	FAttributeUpdate OnAttributeEmpty;

	/**
	 * @brief Delegate fired when the attribute is full.
	 */
	FAttributeUpdate OnAttributeFull;

	/**
	 * @brief Delegate fired when the attribute is updated.
	 * This also fires when the attribute is full or empty.
	 */
	FAttributeUpdate OnAttributeChanged;
	
	ULimenAttributeBase();
	virtual void PostInitProperties() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual bool IsSupportedForNetworking() const override;
	virtual int32 GetFunctionCallspace(UFunction* Function, FFrame* Stack) override;
	virtual bool CallRemoteFunction(UFunction* Function, void* Parameters, FOutParmRec* OutParms, FFrame* Stack) override;

	/**
	 * Determines whether the current instance of ULimenAttributeBase has authority,
	 * typically used to check if the current context is the server in a networked game.
	 *
	 * @return True if the instance has authority, false otherwise.
	 */
	bool HasAuthority() const;
	
	/**
	 * @brief Used for initialization for pawn attributes
	 * @param InOwner The pawn that owns this attribute
	 */
	virtual void Initialize(AActor* InOwner);
	virtual void Deinitialize(AActor* InOwner);
	/**
	 * @brief Used for initialization outside the player's attribute system.
	 */
	virtual void Initialize();
	virtual bool IsInitialized() const;
	
#pragma region FTickableGameObject
	
	virtual void Tick(float DeltaTime) override;
	virtual ETickableTickType GetTickableTickType() const override;
	virtual bool IsTickable() const override;
	virtual TStatId GetStatId() const override;
	virtual bool IsTickableWhenPaused() const override;
	virtual bool IsTickableInEditor() const override;
	virtual UWorld* GetTickableGameObjectWorld() const override;

#pragma endregion 

	/**
	 * @brief Sets the attribute recharge rate.
	 * @param Value The new recharge rate per second.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Attributes")
	void SetRechargeRate(const float Value);
	/**
	 * @brief Getter for the attribute recharge rate.
	 * @returns The recharge rate.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Attributes")
	float GetRechargeRate() const;
	
	UFUNCTION(BlueprintCallable, Category="Limen|Attributes")
	void SetShouldFreezeWhenValueIsReached(const bool bShouldFreeze);
	UFUNCTION(BlueprintCallable, Category="Limen|Attributes")
	bool ShouldFreezeWhenValueIsReached() const;
	
	UFUNCTION(BlueprintCallable, Category="Limen|Attributes")
	void SetFreezeRange(const FFloatRange& NewRange);
	UFUNCTION(BlueprintCallable, Category="Limen|Attributes")
	const FFloatRange& GetFreezeRange() const;
	
	UFUNCTION(BlueprintCallable, Category="Limen|Attributes")
	void SetInitialValue(const float InInitialValue);
	UFUNCTION(BlueprintCallable, Category="Limen|Attributes")
	float GetInitialValue() const;
	
#if WITH_EDITORONLY_DATA
	
	UFUNCTION(BlueprintCallable, Category="Limen|Attributes")
	void SetLogValue(bool bInLogValue);
	UFUNCTION(BlueprintCallable, Category="Limen|Attributes")
	bool IsLoggingValue() const;
	
#endif
	
	UFUNCTION(BlueprintCallable, Category="Limen|Attributes")
	void SetRechargeDelay(const FFloatRange& InRechargeDelay);
	UFUNCTION(BlueprintCallable, Category="Limen|Attributes")
	FFloatRange GetRechargeDelay() const;
	
	/**
	 * @brief Sets the attribute to a new value.
	 * @param Value The new value of the attribute.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Attributes")
	void SetValue(const float Value);
	
	UFUNCTION(BlueprintCallable, Category="Limen|Attributes")
	void SetMaxValue(const float NewMaxValue);

	/**
	 * @brief Modifies the current value by a specified amount.
	 * Negative numbers decrement the current value.
	 * @param Value The amount to change the value by.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Attributes")
	void ModifyValueBy(const float Value);

	/**
	 * @brief Similar to ModifyValueBy but, if it exceeds the attribute's max/min limits, it returns the amount
	 * that exceeds the max/min thresholds (egg. If you remove 5 liters from a full 3 liter container,
	 * it would return 2 liters).
	 * @param Value The amount to change the value by.
	 * @return The overflowed amount.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Attributes")
	float SafeModifyValueBy(const float Value);

	/**
	 * @brief Modifies the current value by a specific percentage (negative percentages would decrement the attribute).
	 * @param Percent The percentage to modify by.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Attributes")
	void ModifyValuePercentageBy(const float Percent);

	/**
	 * @brief Changes the maximum value of this attribute.
	 * @param Value The new maximum value.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Attributes")
	void ModifyMaxValueBy(const float Value);

	/**
	 * @brief Similar to ModifyMaxValueBy but uses percentage.
	 * @param Percent The percentage to modify by.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Attributes")
	void ModifyMaxValuePercentageBy(const float Percent);

	/**
	 * @brief Empties the attribute value.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Attributes")
	void Empty();

	/**
	 * @brief Sets the attribute value to the maximum.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Attributes")
	void Full();

	/**
	 * @brief Gets the current max value.
	 * @return The current max value.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Attributes")
	float GetMaxValue() const;
	/**
	 * @brief Gets the current minimum value.
	 * @return The current minimum value.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Attributes")
	float GetMinValue() const;
	/**
	 * @brief Getter for the current value of this attribute.
	 * @return The current value of the attribute.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Attributes")
	float GetCurrentValue() const;
	/**
	 * @brief Gets the current value of this attribute but in percentage in a [0, 100] range.
	 * @return The percentage of the current value.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Attributes")
	float GetCurrentValueAsPercentage() const;
	/**
	 * @brief Gets the current value of this attribute but in a [0, 1] range.
	 * @return The normalized value of this attribute.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Attributes")
	float GetCurrentValueNormalized() const;

	/**
	 * @brief Checks if thi attribute is empty.
	 * @return True if empty, false if not.
	 */
	UFUNCTION(BlueprintCallable)
	bool IsEmpty() const;
	
	UFUNCTION(BlueprintCallable)
	bool IsFull() const;

	/**
	 * @brief Gets how much is needed to reach the maximum value.
	 * @return How many units are needed to reach the maximum value.
	 */
	UFUNCTION(BlueprintCallable)
	float GetValueUntilMax() const;

	/**
	 * @brief Checks if the current value does not exceed it's limits.
	 * @return True if everything is okay, false if not.
	 */
	bool StatsMakeSense() const;

	void SetCurrentValueAsMax();
	void SetCurrentValueAsMin();

	/**
	 * @brief Sets the current value ignoring restrictions.
	 * @param Value The new value.
	 */
	void SetCurrentValueAs(const float Value);

	ULimenAbilityComponent* GetOwnerAbilityComponent() const;	
	AActor* GetOwner() const;
	template<typename T>
	T* GetOwner() const
	{
		return Cast<T>(GetOwner());
	}

	/**
	 * @brief Freezing an attribute essentially freezing the value not allowing any modifications
	 * @param bShouldFreeze Whether to freeze the attribute
	 */
	void FreezeAttribute(const bool bShouldFreeze);
	bool IsFrozen() const;
	
	ULimenAttributeBase& operator+=(const float Value);
	ULimenAttributeBase& operator-=(const float Value);

protected:
	static constexpr float MinValue = 0.f;
	
	/**
	 * @brief The amount to recharge every second.
	 */
	UPROPERTY(EditAnywhere, Category="Attribute", Replicated)
	float RechargeRate;
	UPROPERTY(EditAnywhere, Category="Attribute")
	bool bShouldFreezeWhenValueIsReached;
	UPROPERTY(EditAnywhere, Category="Attribute", meta=(EditCondition="bShouldFreezeWhenValueIsReached"))
	FFloatRange FreezeRange;
	UPROPERTY(EditAnywhere, Category="Attribute", Replicated)
	float MaxValue;
	UPROPERTY(EditAnywhere, Category="Attribute")
	float InitialValue;
#if WITH_EDITORONLY_DATA
	UPROPERTY(EditAnywhere, Category="Attribute")
	bool bLogValue;
#endif WITH_EDITORONLY_DATA
	UPROPERTY(EditAnywhere, Category="Attribute")
	FFloatRange RechargeDelay;
	
	bool IsBeingUpdatedByRecharge() const;
	
	virtual void Recharge(float DeltaTime);

	virtual void AttributeEmpty();
	virtual void AttributeFull();
	virtual void AttributeUpdated();

	UFUNCTION()
	virtual void OnRep_CurrentValue();
	
private:
	UPROPERTY(SaveGame, ReplicatedUsing=OnRep_CurrentValue)
	float CurrentValue;

	TWeakObjectPtr<AActor> Owner;
	TWeakObjectPtr<ULimenAbilityComponent> OwnerAbilityComponent;
	bool bIsInitialized;
	bool bIsFrozen;
	
	bool bIsBeingUpdatedByRecharge;
	
	FTimerHandle RechargeDelayTimer;
};
