// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Objects/LimenLoadingScreenBackend.h"
#include "LimenLevelTransitionSubsystem.generated.h"


class ULimenLoadingScreenParameters;

UCLASS(Config="Limen")
class LIMENLEVELTRANSITIONS_API ULimenLevelTransitionSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()


public:
	ULimenLoadingScreenBackend::FPSOProgress OnPSOProgressUpdated;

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

protected:
	virtual void BackendPSOProgressNotify(int32 Total, int32 Remaining);

private:
	TStrongObjectPtr<ULimenLoadingScreenBackend> Backend;
	
	TMap<TSoftObjectPtr<UWorld>, TSoftObjectPtr<ULimenLoadingScreenParameters>> LoadingScreens;
	TSoftObjectPtr<ULimenLoadingScreenParameters> DefaultLoadingScreen;
	
	FDelegateHandle PSOProgressHandle;
};
