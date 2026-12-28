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

/** Replicated, bounded meter value with optional recharge and change notifications. */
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
	
	/** Creates an attribute with default bounds, value, and recharge settings. */
	ULimenAttributeBase();
	/** Registers the replicated current value, recharge rate, and maximum. */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	/** Indicates that this attribute can participate in network replication. */
	virtual bool IsSupportedForNetworking() const override;
	/** Routes RPC calls through the owning actor's network context. */
	virtual int32 GetFunctionCallspace(UFunction* Function, FFrame* Stack) override;
	/** Dispatches a remote function call through the owning actor. */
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
	/** Releases the attribute's association with its owning actor. */
	virtual void Deinitialize(AActor* InOwner);
	/**
	 * @brief Used for initialization outside the player's attribute system.
	 * Lifts the freeze applied by Deinitialize. A freeze requested through FreezeAttribute (or reached through
	 * the freeze range) persists, including one applied before initialization, so InitialValue is not applied then.
	 */
	virtual void Initialize();
	/** Reports whether either initialization path has completed. */
	virtual bool IsInitialized() const;
	
#pragma region FTickableGameObject
	
	virtual void Tick(float DeltaTime) override;
	/** Supplies the tick policy for this attribute instance. */
	virtual ETickableTickType GetTickableTickType() const override;
	/** Reports whether this attribute should tick now. */
	virtual bool IsTickable() const override;
	/** Supplies the stat identifier used to profile attribute ticking. */
	virtual TStatId GetStatId() const override;
	/** Reports whether ticking continues while the game is paused. */
	virtual bool IsTickableWhenPaused() const override;
	/** Reports whether this attribute ticks in the editor. */
	virtual bool IsTickableInEditor() const override;
	/** Returns the world associated with this tickable attribute. */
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
	
	/** Sets whether reaching the configured freeze range freezes the attribute. */
	UFUNCTION(BlueprintCallable, Category="Limen|Attributes")
	void SetShouldFreezeWhenValueIsReached(const bool bShouldFreeze);
	/** Returns whether reaching the freeze range freezes the attribute. */
	UFUNCTION(BlueprintCallable, Category="Limen|Attributes")
	bool ShouldFreezeWhenValueIsReached() const;
	
	/** Sets the range whose boundary values trigger freezing when enabled. */
	UFUNCTION(BlueprintCallable, Category="Limen|Attributes")
	void SetFreezeRange(const FFloatRange& NewRange);
	/** Returns the configured range that triggers freezing. */
	UFUNCTION(BlueprintCallable, Category="Limen|Attributes")
	const FFloatRange& GetFreezeRange() const;
	
	/** Sets the value assigned during initialization. */
	UFUNCTION(BlueprintCallable, Category="Limen|Attributes")
	void SetInitialValue(const float InInitialValue);
	/** Returns the value assigned during initialization. */
	UFUNCTION(BlueprintCallable, Category="Limen|Attributes")
	float GetInitialValue() const;
	
#if WITH_EDITORONLY_DATA
	
	/** Enables or disables editor-only logging of value changes. */
	UFUNCTION(BlueprintCallable, Category="Limen|Attributes")
	void SetLogValue(bool bInLogValue);
	/** Returns whether editor-only value logging is enabled. */
	UFUNCTION(BlueprintCallable, Category="Limen|Attributes")
	bool IsLoggingValue() const;
	
#endif
	
	/** Configures the delay range before recharge may resume. */
	UFUNCTION(BlueprintCallable, Category="Limen|Attributes")
	void SetRechargeDelay(const FFloatRange& InRechargeDelay);
	/** Returns the configured delay range before recharge resumes. */
	UFUNCTION(BlueprintCallable, Category="Limen|Attributes")
	FFloatRange GetRechargeDelay() const;
	
	/**
	 * @brief Sets the attribute to a new value.
	 * @param Value The new value of the attribute.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Attributes")
	void SetValue(const float Value);
	
	/** Sets the maximum value and adjusts the attribute's valid upper bound. */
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
	
	/** Reports whether the current value has reached the maximum. */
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

	/** Sets the current value to the configured maximum. */
	void SetCurrentValueAsMax();
	/** Sets the current value to the minimum allowed value. */
	void SetCurrentValueAsMin();

	/**
	 * @brief Sets the current value ignoring restrictions.
	 * @param Value The new value.
	 */
	void SetCurrentValueAs(const float Value);

	/** Returns the component that manages this attribute, if still valid. */
	ULimenAbilityComponent* GetOwnerAbilityComponent() const;
	/** Returns the actor that owns this attribute, if still valid. */
	AActor* GetOwner() const;
	/** Casts the owning actor to the requested actor type. */
	template<typename T>
	T* GetOwner() const
	{
		return Cast<T>(GetOwner());
	}

	/**
	 * @brief Freezing an attribute essentially freezing the value not allowing any modifications
	 * A deinitialized attribute stays frozen until it is initialized again, regardless of this setting.
	 * @param bShouldFreeze Whether to freeze the attribute
	 */
	void FreezeAttribute(const bool bShouldFreeze);
	/** Reports whether value changes are currently blocked. */
	bool IsFrozen() const;
	
	/** Adds to the current value using the attribute's normal bounds handling. */
	ULimenAttributeBase& operator+=(const float Value);
	/** Subtracts from the current value using the attribute's normal bounds handling. */
	ULimenAttributeBase& operator-=(const float Value);

protected:
	/** Lower bound shared by all attributes. */
	static constexpr float MinValue = 0.f;
	
	/**
	 * @brief The amount to recharge every second.
	 */
	UPROPERTY(EditAnywhere, Category="Attribute", Replicated)
	float RechargeRate;
	/** Whether entering FreezeRange freezes this attribute. */
	UPROPERTY(EditAnywhere, Category="Attribute")
	bool bShouldFreezeWhenValueIsReached;
	/** Attribute values that cause freezing when the option is enabled. */
	UPROPERTY(EditAnywhere, Category="Attribute", meta=(EditCondition="bShouldFreezeWhenValueIsReached"))
	FFloatRange FreezeRange;
	/** Upper bound for the attribute's current value. */
	UPROPERTY(EditAnywhere, Category="Attribute", Replicated)
	float MaxValue;
	/** Value assigned when the attribute is initialized. */
	UPROPERTY(EditAnywhere, Category="Attribute")
	float InitialValue;
#if WITH_EDITORONLY_DATA
	/** Whether changes to this attribute are logged in editor builds. */
	UPROPERTY(EditAnywhere, Category="Attribute")
	bool bLogValue;
#endif WITH_EDITORONLY_DATA
	/** Delay range applied before recharge begins after value changes. */
	UPROPERTY(EditAnywhere, Category="Attribute")
	FFloatRange RechargeDelay;
	
	/** Reports whether the current tick is changing the value through recharge. */
	bool IsBeingUpdatedByRecharge() const;
	
	/** Applies recharge for the elapsed time, subject to delay and bounds. */
	virtual void Recharge(float DeltaTime);

	/** Hook called when the attribute reaches its minimum. */
	virtual void AttributeEmpty();
	/** Hook called when the attribute reaches its maximum. */
	virtual void AttributeFull();
	/** Hook called after the attribute value changes. */
	virtual void AttributeUpdated();

	UFUNCTION()
	/** Handles replication of the current attribute value. */
	virtual void OnRep_CurrentValue();
	
private:
	/** Current value, replicated to clients and serialized for save games. */
	UPROPERTY(SaveGame, ReplicatedUsing=OnRep_CurrentValue)
	float CurrentValue;

	/** Non-owning reference to the actor this attribute was initialized for. */
	TWeakObjectPtr<AActor> Owner;
	/** Non-owning reference to the managing ability component. */
	TWeakObjectPtr<ULimenAbilityComponent> OwnerAbilityComponent;
	/** Whether owner initialization has completed. */
	bool bIsInitialized;
	/** Whether value modifications were blocked by FreezeAttribute or the freeze range. */
	bool bIsFrozen;
	/** Whether value modifications are blocked because the attribute was deinitialized. */
	bool bIsFrozenByDeactivation;
	
	/** True while Recharge is responsible for the current value update. */
	bool bIsBeingUpdatedByRecharge;
	
	/** Timer delaying recharge after an attribute value change. */
	FTimerHandle RechargeDelayTimer;
};
