// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Interactables/LimenInteractable.h"
#include "LimenArchiveItem.generated.h"


class ULimenArchive;

/** An interactable world item that registers its bound archive when collected. */
UCLASS()
class LIMENARCHIVES_API ALimenArchiveItem : public ALimenInteractable
{
	GENERATED_BODY()

public:
	/** Creates an archive pickup with its interaction animation disabled by default. */
	explicit ALimenArchiveItem(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
	/** Registers for archive notifications and removes an already-collected pickup. */
	virtual void BeginPlay() override;

	/** Returns whether the bound archive is already present in archive storage. */
	UFUNCTION(BlueprintCallable, Category="Limen|Archives", meta=(ExpandBoolAsExecs="ReturnValue"))
	bool HasAlreadyBeenArchived() const;

protected:
	/** Archive class registered when this item is interacted with. */
	UPROPERTY(EditAnywhere)
	TSoftClassPtr<ULimenArchive> BoundArchiveClass;
	/** Duration of the optional pickup animation, in seconds. */
	UPROPERTY(EditDefaultsOnly)
	float InteractAnimationTime;

	/** Registers the bound archive and completes the pickup interaction. */
	virtual void Interact(AController* InController, APawn* InPawn) override;

	/** Blueprint hook for playing the pickup animation. */
	UFUNCTION(BlueprintImplementableEvent, BlueprintCosmetic)
	void InteractAnimation(const float AnimationTime);

private:
	/** Archive instance created for this pickup interaction. */
	TWeakObjectPtr<ULimenArchive> ArchivePtr;
	/** Timer used to remove the pickup after its animation completes. */
	FTimerHandle InteractAnimationTimerHandle;

	/** Removes this pickup when its matching archive is added elsewhere. */
	UFUNCTION()
	virtual void NewArchiveAdded(ULimenArchive* NewArchive);
};
