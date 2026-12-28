// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "UMG/LimenGenericModalWidget.h"
#include "LimenModalsSubsystem.generated.h"


class ULimenGenericModalWidget;

/** Game-instance service for creating and displaying configured modal widgets. */
UCLASS()
class LIMENMODALS_API ULimenModalsSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** @brief Creates this subsystem only when the process is not a dedicated server. */
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;

	/** @brief Displays the configured confirmation modal with the supplied text. */
	ULimenGenericModalWidget* DisplayConfirmationModal(const FModalParams& InParams);
	/** @brief Displays the configured consent modal with the supplied text. */
	ULimenGenericModalWidget* DisplayConsentModal(const FModalParams& InParams);
	/** @brief Displays the configured timed modal with the supplied text. */
	ULimenGenericModalWidget* DisplayTimedModal(const FModalParams& InParams);

private:
	/** @brief Creates, initializes, and shows a modal when its class and world are valid. */
	ULimenGenericModalWidget* DisplayModalInternal(const TSubclassOf<ULimenGenericModalWidget>& ModalClass, const FModalParams& InParams) const;
};



/// Modals Blueprint Async Actions

UCLASS()
class LIMENMODALS_API UConfirmationModalAsyncAction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:
	/** @brief Broadcast when the confirmation modal is dismissed. */
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FConfirmationModalDelegate, ULimenGenericModalWidget*, ModalWidget);
	/** Blueprint event broadcast after the confirmation modal is dismissed. */
	UPROPERTY(BlueprintAssignable)
	FConfirmationModalDelegate OnModalDismissed;
	
	/** @brief Creates an async action that displays a confirmation modal in the given world. */
	UFUNCTION(BlueprintCallable, Category="Limen|Modals", meta=(WorldContext="WorldContextObject"))
	static UConfirmationModalAsyncAction* DisplayConfirmationModal(const UObject* WorldContextObject, const FModalParams& InParams);

	/** @brief Displays the modal and binds its dismissal response once activated. */
	virtual void Activate() override;
	/** @brief Unbinds the modal response and releases async action references. */
	virtual void SetReadyToDestroy() override;

private:
	/** World in which this async action displays its modal. */
	UPROPERTY()
	TObjectPtr<UWorld> World;
	/** Parameters used to initialize the modal. */
	FModalParams Params;
	/** Modal currently bound to this action, if still alive. */
	TWeakObjectPtr<ULimenGenericModalWidget> ActiveModal;
	/** Whether Activate has already been called. */
	bool bActivated = false;
	/** Whether the dismissal response has already been handled. */
	bool bFinished = false;
	
	/** @brief Handles dismissal and broadcasts the async action completion delegate. */
	void ModalDismissed(ULimenGenericModalWidget* ModalWidget, const bool bAccepted);
};

UCLASS()
class LIMENMODALS_API UConsentModalAsyncAction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:
	/** @brief Broadcast when the consent modal is dismissed, including the user's choice. */
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FConsentModalDelegate, ULimenGenericModalWidget*, ModalWidget, bool, bAccepted);
	/** Blueprint event broadcast after the consent modal is dismissed. */
	UPROPERTY(BlueprintAssignable)
	FConsentModalDelegate OnModalDismissed;
	
	/** @brief Creates an async action that displays a consent modal in the given world. */
	UFUNCTION(BlueprintCallable, Category="Limen|Modals", meta=(WorldContext="WorldContextObject"))
	static UConsentModalAsyncAction* DisplayConsentModal(const UObject* WorldContextObject, const FModalParams& InParams);

	/** @brief Displays the modal and binds its dismissal response once activated. */
	virtual void Activate() override;
	/** @brief Unbinds the modal response and releases async action references. */
	virtual void SetReadyToDestroy() override;

private:
	/** World in which this async action displays its modal. */
	UPROPERTY()
	TObjectPtr<UWorld> World;
	/** Parameters used to initialize the modal. */
	FModalParams Params;
	/** Modal currently bound to this action, if still alive. */
	TWeakObjectPtr<ULimenGenericModalWidget> ActiveModal;
	/** Whether Activate has already been called. */
	bool bActivated = false;
	/** Whether the dismissal response has already been handled. */
	bool bFinished = false;
	
	/** @brief Handles dismissal and broadcasts the async action completion delegate. */
	void ModalDismissed(ULimenGenericModalWidget* ModalWidget, const bool bAccepted);
};
