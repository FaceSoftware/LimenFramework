// Copyright FaceSoftware. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "LimenUpgrade.generated.h"


class ULimenCreditsComponent;
class UCurveFloat;
class AController;

/** Signals that an upgrade has been applied. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FUpgradeApplied, class ULimenUpgrade*, Upgrade);

/**
 * A network-aware, levelled upgrade whose cost and value may be curve-driven.
 *
 * @warning Work in progress: this class may be broken and/or partially implemented.
 */
UCLASS(BlueprintType, Blueprintable)
class LIMENUPGRADES_API ULimenUpgrade : public UObject
{
	GENERATED_BODY()

public:
    /** Broadcast when this upgrade has been applied. */
	UPROPERTY(BlueprintAssignable)
	FUpgradeApplied OnUpgradeApplied;
	
    /** Creates an upgrade with default level and multiplier state. */
	ULimenUpgrade();
    /** Adds replicated upgrade state to the actor channel. */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    /** Indicates that this UObject participates in network replication. */
	virtual bool IsSupportedForNetworking() const override;
    /** Returns the RPC callspace for this upgrade's owning actor. */
	virtual int32 GetFunctionCallspace(UFunction* Function, FFrame* Stack) override;
    /** Routes remote function calls through the owning actor. */
	virtual bool CallRemoteFunction(UFunction* Function, void* Parameters, FOutParmRec* OutParms, FFrame* Stack) override;


	/** Attempts to apply this upgrade for the specified controller and pawn. */
	UFUNCTION(BlueprintCallable, Category="Upgrade")
	void ProcessUpgrade(AController* InController, APawn* InPawn, ULimenCreditsComponent* CreditsComponent);
	/** Reports whether the upgrade can currently be purchased and applied. */
	UFUNCTION(BlueprintCallable, Category="Upgrade")
	virtual bool CanApplyUpgrade(AController* InController, APawn* InPawn, const ULimenCreditsComponent* CreditsComponent) const;
	/** Returns the current applied level. */
	UFUNCTION(BlueprintCallable, Category="Upgrade")
	int32 GetCurrentUpgradeLevel() const;

	/** Evaluates the purchase cost at the supplied level. */
	UFUNCTION(BlueprintCallable, Category="Upgrade")
	virtual int32 GetCost(int32 Level) const;
	/** Sets the multiplier applied to upgrade costs. */
	UFUNCTION(BlueprintCallable, Category="Upgrade")
	virtual void SetCostMultiplier(const float NewMultiplier);
	/** Evaluates the upgrade value at the supplied level. */
	UFUNCTION(BlueprintCallable, Category="Upgrade")
	virtual float GetUpgradeValue(int32 Level) const;
	/** Sets the multiplier applied to upgrade values. */
	UFUNCTION(BlueprintCallable, Category="Upgrade")
	virtual void SetValueMultiplier(const float NewMultiplier);

protected:
	/** Display name shown for this upgrade. */
	UPROPERTY(EditDefaultsOnly, Category="Upgrade", BlueprintReadOnly)
	FText UpgradeName;
	/** Description shown for this upgrade. */
	UPROPERTY(EditDefaultsOnly, Category="Upgrade", BlueprintReadOnly)
	FText UpgradeDescription;
	/** Highest level this upgrade can reach. */
	UPROPERTY(EditDefaultsOnly, Category="Upgrade", BlueprintReadOnly, meta=(ClampMin="0"))
	int32 MaxLevel;
	/** Curve mapping levels to purchase costs. */
	UPROPERTY(EditDefaultsOnly, Category="Upgrade", BlueprintReadOnly)
	TObjectPtr<UCurveFloat> CostFunction;
	/** Curve mapping levels to upgrade values. */
	UPROPERTY(EditDefaultsOnly, Category="Upgrade", BlueprintReadOnly)
	TObjectPtr<UCurveFloat> UpgradeFunction;

	/** Applies the computed value to the target; implemented by upgrade subclasses. */
	virtual void ProcessUpgradeInternal(AController* InController, APawn* InPawn, float NewUpgradeValue);
	/** Notifies subclasses that the current level changed. */
	virtual void CurrentLevelChanged();

private:
	/** Replicated level, with a notification when clients receive a change. */
	UPROPERTY(ReplicatedUsing=OnRep_CurrentLevel, BlueprintReadOnly, meta=(AllowPrivateAccess=true))
	int32 CurrentLevel;
	/** Controller associated with the most recent application. */
	UPROPERTY(Replicated)
	TWeakObjectPtr<AController> BoundController;
	/** Pawn associated with the most recent application. */
	UPROPERTY(Replicated)
	TWeakObjectPtr<APawn> BoundPawn;
	/** Current multiplier applied to calculated costs. */
	UPROPERTY(Replicated)
	float UpgradeCostMultiplier;
	/** Cached level and cost multiplier used for the last cost calculation. */
	TPair<int32, float> LastUpgradeCostMultiplierLevel;
	/** Current multiplier applied to calculated upgrade values. */
	UPROPERTY(Replicated)
	float UpgradeValueMultiplier;
	/** Cached level and value multiplier used for the last value calculation. */
	TPair<int32, float> LastUpgradeValueMultiplierLevel;

	/** Applies a replicated level update on clients. */
	UFUNCTION()
	void OnRep_CurrentLevel();

	/** Applies an upgrade on all clients and the server. */
	UFUNCTION(NetMulticast, Reliable)
	void Multicast_ProcessUpgrade(AController* InController, APawn* InPawn, float NewUpgradeValue);
};
