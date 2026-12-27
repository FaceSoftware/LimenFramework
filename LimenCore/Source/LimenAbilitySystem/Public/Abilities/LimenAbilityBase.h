// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Tickable.h"
#include "LimenStorageItem.h"
#include "LimenAbilityBase.generated.h"


class ULimenAbilityComponent;
class AController;
/** Base class for owner-bound, tickable abilities managed by ULimenAbilityComponent. */
UCLASS(Abstract)
class LIMENABILITYSYSTEM_API ULimenAbilityBase : public ULimenStorageItem, public FTickableGameObject
{
	GENERATED_BODY()

public:
	ULimenAbilityBase();
	/** Completes UObject property initialization for this ability. */
	virtual void PostInitProperties() override;
	/** Returns the owning actor's world when available. */
	virtual UWorld* GetWorld() const override;
	/** Indicates that this ability can participate in network replication. */
	virtual bool IsSupportedForNetworking() const override;
	/** Routes RPC calls through the owning actor's network context. */
	virtual int32 GetFunctionCallspace(UFunction* Function, FFrame* Stack) override;
	/** Dispatches a remote function call through the owning actor. */
	virtual bool CallRemoteFunction(UFunction* Function, void* Parameters, FOutParmRec* OutParms, FFrame* Stack) override;
	
	/**
	 * @brief Called by the ability component after instancing this object
	 * @param InOwner The owner of this ability
	 */
	virtual void Initialize(AActor* InOwner);
	/** Returns whether Initialize has completed for this ability. */
	bool IsInitialized() const;
	/** Releases this ability's association with its owner. */
	virtual void Deinitialize(AActor* InOwner);
	/**
	 * @brief Forces the deactivation of the ability, useful if the player has died and the abilities should not persist.
	 * Should be overriden. The default implementation only sets the ShouldForcefullyDeactivate() flag.
	 */
	virtual void ForceDeactivateAbility();
	
	/** Returns whether a forced deactivation has been requested. */
	bool ShouldForcefullyDeactivate() const;

#pragma region FTickableGameObject Interface Start

	virtual void Tick(float DeltaTime) override;
	/** Supplies the tick policy for this ability instance. */
	virtual ETickableTickType GetTickableTickType() const override final;
	/** Reports whether the ability should tick now. */
	virtual bool IsTickable() const override final;
	/** Supplies the stat identifier used to profile ability ticking. */
	virtual TStatId GetStatId() const override final;
	/** Reports whether ticking continues while the game is paused. */
	virtual bool IsTickableWhenPaused() const override final;
	/** Reports whether this ability ticks in the editor. */
	virtual bool IsTickableInEditor() const override final;
	/** Returns the world associated with this tickable ability. */
	virtual UWorld* GetTickableGameObjectWorld() const override final;

#pragma endregion
	
protected:
	/** Returns the component that owns this ability, if still valid. */
	ULimenAbilityComponent* GetOwnerAbilityComponent() const;
	/** Returns the actor that owns this ability, if still valid. */
	AActor* GetOwner() const;
	/** Casts the owning actor to the requested actor type. */
	template<typename T>
	T* GetOwner() const
	{
		static_assert(TIsDerivedFrom<T, AActor>::Value);
		return Cast<T>(GetOwner());
	}
	
	UFUNCTION(BlueprintImplementableEvent, BlueprintCosmetic)
	/** Blueprint hook called when the ability is activated. */
	void BP_OnAbilityActivated(AController* Controller, APawn* Pawn);

private:
	/** Non-owning reference to the actor this ability was initialized for. */
	TWeakObjectPtr<AActor> Owner;
	/** Non-owning reference to the managing ability component. */
	TWeakObjectPtr<ULimenAbilityComponent> AbilityComponent;

	/** Whether owner initialization has completed. */
	bool bIsInitialized;
	/** Whether the ability has been marked for forced deactivation. */
	bool bShouldForcefullyDeactivate;
};
