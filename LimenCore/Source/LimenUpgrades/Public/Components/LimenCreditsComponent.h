// Copyright FaceSoftware. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "LimenCreditsComponent.generated.h"


/** Signals a credit balance update and supplies its formatted value. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FCreditsUpdate, class ULimenCreditsComponent*, CreditsComponent, const FString, NewCreditsString);

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
/** Replicated credit balance with authority-checked deposit and withdrawal operations. */
class LIMENUPGRADES_API ULimenCreditsComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Broadcast when the replicated credit balance changes. */
	UPROPERTY(BlueprintAssignable)
	FCreditsUpdate OnCreditsUpdated;

	/** Creates a replicated component with an empty balance. */
	explicit ULimenCreditsComponent(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
	/** Registers the balance for replication. */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	/** Initializes the balance from the configured starting amount. */
	virtual void BeginPlay() override;

	/** Adds credits after applying the configured multiplier. */
	UFUNCTION(BlueprintCallable, Category="Credits")
	void DepositCredits(const int64 NewCredits);
	/** Removes credits when the balance permits; returns whether it succeeded. */
	UFUNCTION(BlueprintCallable, Category="Credits")
	bool WithdrawCredits(const int64 OutCredits);
	/** Returns the current balance formatted as a string. */
	UFUNCTION(BlueprintCallable, Category="Credits")
	FString GetCreditsString() const;
	/** Returns the current credit balance. */
	int64 GetCredits() const;
	/** Sets the balance assigned when play begins. */
	void SetStartingCredits(const int32 NewStartingCredits);
	/** Sets the multiplier applied to future deposits. */
	void SetCreditsMultiplier(const float NewMultiplier);

protected:
	/** Whether withdrawals may reduce the balance below zero. */
	UPROPERTY(EditDefaultsOnly, Category="Credits", BlueprintReadOnly)
	bool bAllowNegativeBalance;
	/** Initial credit balance assigned at begin play. */
	UPROPERTY(EditDefaultsOnly, Category="Credits")
	uint64 StartingCredits;

	/** Broadcasts the current balance to listeners. */
	virtual void CreditsUpdated();

private:
	/** Multiplier applied to deposited credits. */
	float Multiplier;
	/** Replicated current credit balance. */
	UPROPERTY(ReplicatedUsing=OnRep_CurrentCredits, Transient)
	uint64 CurrentCredits;

	/** Notifies listeners after receiving a replicated balance. */
	UFUNCTION()
	void OnRep_CurrentCredits();
};
