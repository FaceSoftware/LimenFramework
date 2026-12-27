// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/LimenBaseHudWidget.h"
#include "LimenLoadingScreenWidget.generated.h"


class ALimenBaseHUD;
/**
 * @brief Loading screen widget displayed during level transitions.
 * Subscribes to the level transition subsystem for PSO progress and completion events,
 * and attaches itself directly to the game viewport so it survives across level changes.
 */
UCLASS()
class LIMENLEVELTRANSITIONS_API ULimenLoadingScreenWidget : public ULimenWidget
{
	GENERATED_BODY()

public:	
	/** @brief Constructor; places the widget at the loading screen widget level (40). */
	explicit ULimenLoadingScreenWidget(const FObjectInitializer& ObjectInitializer);
	
	/** @brief Returns true when the widget is visible and has been shown. */
	virtual bool IsShowing() const override;
	/** @brief Returns true when the widget is hidden or was never shown. */
	virtual bool IsHiding() const override;
	
protected:
	/** @brief Binds this widget to the level transition subsystem progress and completion delegates. */
	virtual void NativeConstruct() override;
	/** @brief Unbinds from the level transition subsystem delegates. */
	virtual void NativeDestruct() override;
	
	/** @brief Receives PSO batching progress updates; empty hook for C++ subclasses to override. */
	virtual void PSOBatchingUpdated(const int32 Total, const int32 Left);
	/** @brief Receives the loading completed notification; empty hook for C++ subclasses to override. */
	virtual void LoadingCompleted();
	
	/** @brief Blueprint event for PSO batching progress updates. */
	UFUNCTION(BlueprintImplementableEvent, Category="Limen|Loading Screen", meta=(DisplayName="On PSO Batching Updated"))
	void K2_OnPSOBatchingUpdated(int32 Total, int32 Left);
	/** @brief Blueprint event for the loading completed notification. */
	UFUNCTION(BlueprintImplementableEvent, Category="Limen|Loading Screen", meta=(DisplayName="On Loading Completed"))
	void K2_OnLoadingCompleted();
	
private:
	/** @brief Calls PSOBatchingUpdated and then the Blueprint event. */
	void HandlePSOBatchingUpdated(int32 Total, int32 Left);
	/** @brief Calls LoadingCompleted and then the Blueprint event. */
	void HandleLoadingCompleted();
	/**
	 * @brief Adds the widget content directly to the game viewport at its widget level,
	 * keeping it persistent between level changes instead of using the default AddToViewport path.
	 */
	virtual void ShowWidgetMethod() override;
	/** @brief Removes the widget content from the game viewport and marks it hidden. */
	virtual void HideWidgetMethod() override;
	

	/** @brief Tracks whether ShowWidgetMethod has been called since the last hide. */
	bool bIsShowing;
};
