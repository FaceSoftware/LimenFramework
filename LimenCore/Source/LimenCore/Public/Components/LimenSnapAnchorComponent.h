// Copyright FaceSoftware. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ArrowComponent.h"
#include "LimenSnapAnchorComponent.generated.h"


class ULimenAnchorPointComponent;


DECLARE_DYNAMIC_MULTICAST_DELEGATE(FActorAchored);

/**
 * @brief The component that attaches to an anchor point
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LIMENCORE_API ULimenSnapAnchorComponent : public UArrowComponent
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable)
	static ULimenSnapAnchorComponent* GetAnchorByTargetId(const AActor* InActor, const FName& TargetId);

	UPROPERTY(BlueprintAssignable)
	FActorAchored OnAnchored;

	ULimenSnapAnchorComponent();
	virtual void OnComponentDestroyed(bool bDestroyingHierarchy) override;

	UFUNCTION(BlueprintCallable)
	virtual void AnchorTo(ULimenAnchorPointComponent* InTarget, bool bAttachToAnchor = true);
	UFUNCTION(BlueprintCallable)
	virtual void AnchorToActor(AActor* InTarget, FName AnchorId, bool bAttachToAnchor = true);
	UFUNCTION(BlueprintCallable)
	virtual void RemoveCurrentAnchor(bool bDetachFromAnchor = true);
	UFUNCTION(BlueprintCallable)
	virtual const FName& GetTargetAnchorId() const;

	ULimenAnchorPointComponent* GetCurrentAnchor() const;

	UFUNCTION(CallInEditor, Category = "Debug", DisplayName="Anchor To Target")
	void DEBUG_AnchorToTarget();
	UFUNCTION(CallInEditor, Category = "Debug", DisplayName="Remove Anchor")
	void DEBUG_RemoveAnchor();

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Anchor")
	FName TargetAnchorId;

	UPROPERTY(EditAnywhere, Category = "Debug")
	TWeakObjectPtr<AActor> AnchorTargetActor;
	UPROPERTY(EditAnywhere, Category = "Debug")
	bool bAttach;

private:
	friend class ULimenAnchorPointComponent;
	UPROPERTY(BlueprintReadOnly, meta=(AllowPrivateAccess=true))
	TWeakObjectPtr<ULimenAnchorPointComponent> CurrentAnchor;
};


DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FActorAchoredWithActorPtr, ULimenSnapAnchorComponent*, AnchoredComponent);

/**
 * @brief An anchor point
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LIMENCORE_API ULimenAnchorPointComponent : public UArrowComponent
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable)
	FActorAchoredWithActorPtr OnNewAnchoredActor;
	UPROPERTY(BlueprintAssignable)
	FActorAchoredWithActorPtr OnActorAnchorRemoved;

	ULimenAnchorPointComponent();
	virtual void OnComponentDestroyed(bool bDestroyingHierarchy) override;

	UFUNCTION(BlueprintCallable)
	virtual bool Anchor(ULimenSnapAnchorComponent* InRequestor, bool bAttachToAnchor = true);
	UFUNCTION(BlueprintCallable)
	virtual void RemoveAnchor(ULimenSnapAnchorComponent* InRequestor, bool bDetachFromAnchor = true);

	UFUNCTION(BlueprintCallable)
	bool HasAnyAnchoredComponents() const;
	const FName& GetAnchorId() const;
	const TArray<ULimenSnapAnchorComponent*>& GetAnchoredComponents() const;

protected:
	UPROPERTY(EditAnywhere, Category = "Anchor", BlueprintReadOnly)
	FName AnchorId;

private:
	UPROPERTY(BlueprintReadOnly, meta=(AllowPrivateAccess=true))
	TArray<ULimenSnapAnchorComponent*> AnchoredComponents;
};
