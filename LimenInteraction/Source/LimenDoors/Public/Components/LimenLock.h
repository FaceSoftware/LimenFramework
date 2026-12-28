// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "LimenLock.generated.h"


class AController;
class ALimenKey;

/** Component that validates a keyword before changing a lock's state. */
UCLASS(BlueprintType, ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LIMENDOORS_API ULimenLock : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Events emitted after a successful lock or unlock transition. */
	DECLARE_MULTICAST_DELEGATE_TwoParams(FLimenLockEvent, AController* /* Controller */, APawn* /* Pawn */);
	
	FLimenLockEvent OnUnlocked; ///< Broadcast when the lock becomes unlocked.
	FLimenLockEvent OnLocked; ///< Broadcast when the lock becomes locked.
	
	/** Creates an active lock, initially unlocked unless configured otherwise. */
	explicit ULimenLock(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
	/** Applies the configured initial lock state when the component begins play. */
	virtual void BeginPlay() override;

	/** Sets the state applied when play begins. */
	void SetStartLocked(const bool bNewLocked);

	/** Replaces the keyword accepted by this lock. */
	UFUNCTION(BlueprintCallable)
	void SetKeyword(const FName& NewKeyword);
	/** Returns the keyword required to operate this lock. */
	UFUNCTION(BlueprintCallable)
	FName GetKeyword() const;
	
	/** Returns false when this component is inactive, regardless of stored state. */
	UFUNCTION(BlueprintCallable)
	virtual bool IsLocked() const;
	/** Directly assigns the stored lock state without emitting transition events. */
	UFUNCTION(BlueprintCallable)
	virtual void SetLockedState(const bool bLocked);

	/** Changes state only when active and the supplied keyword matches. */
	UFUNCTION(BlueprintCallable)
	bool ChangeLockedState(AController* Controller, APawn* Pawn, FName Test, const bool bLock);
	/** Tries each keyword in order and changes state on the first accepted one. */
	bool ChangeLockedState(AController* Controller, APawn* Pawn, const TArray<const FName>& Test, const bool bLock);
	/** Returns whether the supplied keyword matches this lock. */
	UFUNCTION(BlueprintCallable)
	bool TryKeyword(const FName& Test) const;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Limen")
	FName Keyword; ///< Keyword required by ChangeLockedState.

private:
	UPROPERTY(EditAnywhere, Category="Limen")
	bool bStartLocked; ///< Initial state, applied only while the component is active at BeginPlay.
	bool bIsLocked; ///< Stored state; queried through IsLocked to account for activation.
};
