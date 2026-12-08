// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Objects/LimenLoadingScreenLiaison.h"
#include "LimenLevelTransitionSubsystem.generated.h"


class ULimenLoadingScreenParameters;

/**
 * @brief Game instance subsystem that owns the loading screen backend and forwards its events.
 * Creates the liaison class configured in ULimenLoadingScreenSettings and re-broadcasts
 * PSO progress and loading completion to listeners such as loading screen widgets.
 */
UCLASS(Config="Limen")
class LIMENLEVELTRANSITIONS_API ULimenLevelTransitionSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()


public:
	/** @brief Broadcast with PSO batching progress (total and remaining) from the backend. */
	ULimenLoadingScreenLiaison::FPSOProgress OnPSOProgressUpdated;
	/** @brief Broadcast when the backend reports that loading work is complete. */
	ULimenLoadingScreenLiaison::FLoadingCompleted OnLoadingCompleted;

	/** @brief Constructor. */
	ULimenLevelTransitionSubsystem();
	
	/** @brief Only creates this subsystem when a valid liaison class is configured and not on dedicated servers/commandlets. */
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	
	/** @brief Loads the loading screen configuration, creates the backend liaison and binds its delegates. */
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	/** @brief Unbinds backend delegates and tears the backend down. */
	virtual void Deinitialize() override;

	/**
	 * @brief Returns whether a loading screen is currently active.
	 * @return True if the backend reports an active loading screen, false otherwise (including no backend).
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Level Transition Subsystem")
	bool IsLoadingScreenActive() const;
	
	/**
	 * @brief Returns the number of PSO precompiles still remaining.
	 * @return Remaining PSO count, or 0 when no backend exists.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Level Transition Subsystem")
	int32 GetPSOsLeft() const;
	/**
	 * @brief Returns the total number of PSO precompiles tracked for the current transition.
	 * @return Total PSO count, or 0 when no backend exists.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Level Transition Subsystem")
	int32 GetTotalPSOs() const;
	/**
	 * @brief Returns the parameters of the loading screen currently in use.
	 * @return Current loading screen parameters, or nullptr when no backend exists.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Level Transition Subsystem")
	const ULimenLoadingScreenParameters* GetCurrentLoadingScreenParameters() const;

protected:
	/** @brief Forwards a backend PSO progress update to OnPSOProgressUpdated. */
	virtual void BackendPSOProgressNotify(int32 Total, int32 Remaining);
	/** @brief Forwards a backend completion notification to OnLoadingCompleted. */
	virtual void BackendLoadingCompletedNotify();

private:
	friend struct FLimenTravelTestAccess;

	/** @brief The loading screen backend liaison created from the developer settings. */
	TStrongObjectPtr<ULimenLoadingScreenLiaison> Backend;
	
	/** @brief Per-world loading screen parameters copied from the developer settings. */
	TMap<TSoftObjectPtr<UWorld>, TSoftObjectPtr<ULimenLoadingScreenParameters>> LoadingScreens;
	/** @brief Fallback loading screen parameters copied from the developer settings. */
	TSoftObjectPtr<ULimenLoadingScreenParameters> DefaultLoadingScreen;
	
	/** @brief Handle of the backend PSO progress delegate binding. */
	FDelegateHandle PSOProgressHandle;
	/** @brief Handle of the backend loading completed delegate binding. */
	FDelegateHandle LoadingCompletedHandle;
};
