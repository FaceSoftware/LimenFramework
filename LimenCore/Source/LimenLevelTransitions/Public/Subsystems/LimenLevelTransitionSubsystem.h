// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Objects/LimenLoadingScreenLiaison.h"
#include "LimenLevelTransitionSubsystem.generated.h"


class ULimenLoadingScreenParameters;

UCLASS(Config="Limen")
class LIMENLEVELTRANSITIONS_API ULimenLevelTransitionSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()


public:
	ULimenLoadingScreenLiaison::FPSOProgress OnPSOProgressUpdated;
	ULimenLoadingScreenLiaison::FLoadingCompleted OnLoadingCompleted;

	ULimenLevelTransitionSubsystem();
	
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category="Limen|Level Transition Subsystem")
	bool IsLoadingScreenActive() const;
	
	UFUNCTION(BlueprintCallable, Category="Limen|Level Transition Subsystem")
	int32 GetPSOsLeft() const;
	UFUNCTION(BlueprintCallable, Category="Limen|Level Transition Subsystem")
	int32 GetTotalPSOs() const;
	UFUNCTION(BlueprintCallable, Category="Limen|Level Transition Subsystem")
	const ULimenLoadingScreenParameters* GetCurrentLoadingScreenParameters() const;

protected:
	virtual void BackendPSOProgressNotify(int32 Total, int32 Remaining);
	virtual void BackendLoadingCompletedNotify();

private:
	friend struct FLimenTravelTestAccess;

	TStrongObjectPtr<ULimenLoadingScreenLiaison> Backend;
	
	TMap<TSoftObjectPtr<UWorld>, TSoftObjectPtr<ULimenLoadingScreenParameters>> LoadingScreens;
	TSoftObjectPtr<ULimenLoadingScreenParameters> DefaultLoadingScreen;
	
	FDelegateHandle PSOProgressHandle;
	FDelegateHandle LoadingCompletedHandle;
};
