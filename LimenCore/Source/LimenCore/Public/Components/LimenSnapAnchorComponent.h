// Copyright FaceSoftware. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ArrowComponent.h"
#include "LimenSnapAnchorComponent.generated.h"


class ULimenAnchorPointComponent;


/** @brief Delegate broadcast when an actor becomes anchored to an anchor point. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FActorAchored);

/**
 * @brief The component that attaches to an anchor point
 * Snaps its owner actor to a ULimenAnchorPointComponent, optionally attaching it to the anchor,
 * and broadcasts OnAnchored once anchored.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LIMENCORE_API ULimenSnapAnchorComponent : public UArrowComponent
{
	GENERATED_BODY()

public:
	/**
	 * @brief Finds the snap anchor component on an actor by its target anchor id.
	 * @param InActor Actor to search for a snap anchor component.
	 * @param TargetId Anchor id to look for.
	 * @return The matching snap anchor component, or nullptr if none was found.
	 */
	UFUNCTION(BlueprintCallable)
	static ULimenSnapAnchorComponent* GetAnchorByTargetId(const AActor* InActor, const FName& TargetId);

	/** @brief Broadcast when this component becomes anchored to an anchor point. */
	UPROPERTY(BlueprintAssignable)
	FActorAchored OnAnchored;

	/** @brief Sets default anchor configuration values. */
	ULimenSnapAnchorComponent();
	/** @brief Clears the current anchor reference when the component is destroyed. */
	virtual void OnComponentDestroyed(bool bDestroyingHierarchy) override;

	/**
	 * @brief Anchors this component to a specific anchor point component.
	 * @param InTarget Anchor point to snap to.
	 * @param bAttachToAnchor Whether to attach the owner actor's root to the anchor.
	 */
	UFUNCTION(BlueprintCallable)
	virtual void AnchorTo(ULimenAnchorPointComponent* InTarget, bool bAttachToAnchor = true);
	/**
	 * @brief Finds an anchor point on an actor by id and anchors this component to it.
	 * @param InTarget Actor containing the anchor point.
	 * @param AnchorId Id of the anchor point to use.
	 * @param bAttachToAnchor Whether to attach the owner actor's root to the anchor.
	 */
	UFUNCTION(BlueprintCallable)
	virtual void AnchorToActor(AActor* InTarget, FName AnchorId, bool bAttachToAnchor = true);
	/**
	 * @brief Removes the current anchor and detaches from it if requested.
	 * @param bDetachFromAnchor Whether to detach the owner actor's root from the anchor.
	 */
	UFUNCTION(BlueprintCallable)
	virtual void RemoveCurrentAnchor(bool bDetachFromAnchor = true);
	/** @brief Returns the id of the anchor this component is currently targeting. */
	UFUNCTION(BlueprintCallable)
	virtual const FName& GetTargetAnchorId() const;

	/** @brief Returns the anchor point component currently anchored to, or nullptr if none. */
	ULimenAnchorPointComponent* GetCurrentAnchor() const;

	/** @brief Debug helper that anchors this component to the configured AnchorTargetActor. */
	UFUNCTION(CallInEditor, Category = "Debug", DisplayName="Anchor To Target")
	void DEBUG_AnchorToTarget();
	/** @brief Debug helper that removes the current anchor. */
	UFUNCTION(CallInEditor, Category = "Debug", DisplayName="Remove Anchor")
	void DEBUG_RemoveAnchor();

protected:
	/** @brief Id of the anchor point this component targets on its anchor target actor. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Anchor")
	FName TargetAnchorId;

	/** @brief Actor searched for the target anchor when anchoring via AnchorToActor. */
	UPROPERTY(EditAnywhere, Category = "Debug")
	TWeakObjectPtr<AActor> AnchorTargetActor;
	/** @brief Whether to attach the owner actor's root to the anchor when anchoring. */
	UPROPERTY(EditAnywhere, Category = "Debug")
	bool bAttach;

private:
	friend class ULimenAnchorPointComponent;
	/** @brief The anchor point component currently anchored to. */
	UPROPERTY(BlueprintReadOnly, meta=(AllowPrivateAccess=true))
	TWeakObjectPtr<ULimenAnchorPointComponent> CurrentAnchor;
};


/** @brief Delegate broadcast when an actor anchors to or unanchors from an anchor point; carries the snap component. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FActorAchoredWithActorPtr, ULimenSnapAnchorComponent*, AnchoredComponent);

/**
 * @brief An anchor point
 * Receives snap anchor components via Anchor/RemoveAnchor, tracks them in AnchoredComponents,
 * and broadcasts the corresponding delegates on changes.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LIMENCORE_API ULimenAnchorPointComponent : public UArrowComponent
{
	GENERATED_BODY()

public:
	/** @brief Broadcast when a snap anchor component anchors to this point. */
	UPROPERTY(BlueprintAssignable)
	FActorAchoredWithActorPtr OnNewAnchoredActor;
	/** @brief Broadcast when a snap anchor component removes its anchor from this point. */
	UPROPERTY(BlueprintAssignable)
	FActorAchoredWithActorPtr OnActorAnchorRemoved;

	/** @brief Sets default anchor id values. */
	ULimenAnchorPointComponent();
	/** @brief Clears anchored component references when the component is destroyed. */
	virtual void OnComponentDestroyed(bool bDestroyingHierarchy) override;

	/**
	 * @brief Anchors a snap anchor component to this point.
	 * @param InRequestor Snap anchor component requesting the anchor.
	 * @param bAttachToAnchor Whether the requestor should attach its owner actor's root here.
	 * @return True if the anchor was accepted, false otherwise.
	 */
	UFUNCTION(BlueprintCallable)
	virtual bool Anchor(ULimenSnapAnchorComponent* InRequestor, bool bAttachToAnchor = true);
	/**
	 * @brief Removes a snap anchor component's anchor from this point.
	 * @param InRequestor Snap anchor component removing its anchor.
	 * @param bDetachFromAnchor Whether the requestor should detach its owner actor's root.
	 */
	UFUNCTION(BlueprintCallable)
	virtual void RemoveAnchor(ULimenSnapAnchorComponent* InRequestor, bool bDetachFromAnchor = true);

	/** @brief Returns whether any snap anchor components are currently anchored to this point. */
	UFUNCTION(BlueprintCallable)
	bool HasAnyAnchoredComponents() const;
	/** @brief Returns the id identifying this anchor point. */
	const FName& GetAnchorId() const;
	/** @brief Returns all snap anchor components currently anchored to this point. */
	const TArray<ULimenSnapAnchorComponent*>& GetAnchoredComponents() const;

protected:
	/** @brief Id identifying this anchor point on its host actor. */
	UPROPERTY(EditAnywhere, Category = "Anchor", BlueprintReadOnly)
	FName AnchorId;

private:
	/** @brief Snap anchor components currently anchored to this point. */
	UPROPERTY(BlueprintReadOnly, meta=(AllowPrivateAccess=true))
	TArray<ULimenSnapAnchorComponent*> AnchoredComponents;
};
