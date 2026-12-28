// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "Network/LimenNetworkUtils.h"
#include "LimenGameStateBase.generated.h"

class ALimenPlayerStateBase;


/** Fast-array entry containing a weak reference to a registered player state. */
USTRUCT()
struct FReplicatedPlayerArrayItem : public FFastArraySerializerItem
{
	GENERATED_BODY()

	/** Player state represented by this replicated entry. */
	UPROPERTY()
	TWeakObjectPtr<APlayerState> PlayerState;

	/** Constructs an empty player entry. */
	FReplicatedPlayerArrayItem() = default;
	/** Constructs an entry for the specified player state. */
	explicit FReplicatedPlayerArrayItem(APlayerState* InPlayerState);
	/** Compares this entry with another by player-state identity. */
	bool operator==(const FReplicatedPlayerArrayItem& Other) const;
	/** Tests whether this entry refers to the specified player state. */
	bool operator==(const APlayerState* Test) const;
};

/** Replicated fast array of player-state entries. */
USTRUCT()
struct FReplicatedPlayerArray : public FFastArraySerializer
{
	GENERATED_BODY()

	/** Player entries included in replication. */
	UPROPERTY()
	TArray<FReplicatedPlayerArrayItem> Items;

	/** Serializes only changed player entries for network replication. */
	bool NetDeltaSerialize(FNetDeltaSerializeInfo & DeltaParms);	
};
DECLARE_STRUCT_OPS_TYPE_TRAITS(FReplicatedPlayerArray)


/** Broadcast when the game state's registered player list changes. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPlayerListChanged, const TArray<APlayerState*>&, PlayersList);

/** Game state that replicates and exposes the current player-state registry. */
UCLASS()
class LIMENGAMEFRAMEWORK_API ALimenGameStateBase : public AGameStateBase
{
	GENERATED_BODY()

public:
	/** Broadcast with the refreshed player list whenever membership changes. */
	UPROPERTY(BlueprintAssignable)
	FPlayerListChanged OnPlayerListChanged;

	/** Registers network replication for the player array. */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	/** Adds a valid player state to the registry if it is not already present. */
	void AddPlayerToPlayerList(APlayerState* NewPlayer);
	/** Removes a player state from the registry if it is present. */
	void RemovePlayerFromPlayerList(APlayerState* Player);
	/** Returns the current player list. */
	UFUNCTION(BlueprintCallable)
	const TArray<APlayerState*>& GetPlayerList() const;

protected:
	/** Rebuilds the public list and broadcasts its updated contents. */
	virtual void PlayersListChanged();

private:
	/** Replicated fast array used as the authoritative player registry. */
	UPROPERTY(ReplicatedUsing="OnRep_LimenPlayerList")
	FReplicatedPlayerArray ReplicatedPlayerList;
	/** Locally accessible player-state list rebuilt from the replicated array. */
	UPROPERTY()
	TArray<APlayerState*> PlayerList;

	/** Refreshes the local player list when replicated membership changes. */
	UFUNCTION()
	virtual void OnRep_LimenPlayerList();
};
