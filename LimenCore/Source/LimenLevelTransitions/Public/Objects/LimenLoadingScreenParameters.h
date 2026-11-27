// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "UMG/LimenLoadingScreenWidget.h"
#include "LimenLoadingScreenParameters.generated.h"


UENUM()
enum class ELimenLoadingScreenBehaviour : uint8
{
	/**
	 * @brief The loading screen only disappears after it's minimum time.
	 */
	Timed,
	/**
	 * @brief The loading screen disappears after it's minimum time or if the user dismisses it.
	 */
	Dismissable,
	/**
	 * @brief The loading screen only disappears if the user dismisses it.
	 */
	Persistent,
};

UCLASS(Blueprintable, NotBlueprintType)
class LIMENLEVELTRANSITIONS_API ULimenLoadingScreenParameters : public UDataAsset
{
	GENERATED_BODY()

public:	
	ULimenLoadingScreenParameters() : LoadingScreenWidget(nullptr), Behaviour(ELimenLoadingScreenBehaviour::Timed),
	                                  MinimumDisplayTime(3.f), KeysToDismiss({EKeys::SpaceBar})
	{
	}
	
	TSubclassOf<ULimenLoadingScreenWidget> GetLoadingScreenWidgetClass() const
	{
		return LoadingScreenWidget.LoadSynchronous();
	}
	
	ELimenLoadingScreenBehaviour GetLoadingScreenBehaviour() const
	{
		return Behaviour;
	}
	
	bool CanEverBeDismissed() const
	{
		return Behaviour != ELimenLoadingScreenBehaviour::Timed;
	}

	float GetMinimumDisplayTimeSeconds() const
	{
		return MinimumDisplayTime;
	}
	
	float GetPostCompleteDisplayTime() const
	{
		return MinimumDisplayTime;
	}
	
	const TSet<FKey>& GetKeysToDismiss() const
	{
		return KeysToDismiss;
	}
	
protected:
	UPROPERTY(EditDefaultsOnly)
	TSoftClassPtr<ULimenLoadingScreenWidget> LoadingScreenWidget;
	
	UPROPERTY(EditDefaultsOnly)
	ELimenLoadingScreenBehaviour Behaviour;
	
	UPROPERTY(EditDefaultsOnly, meta=(EditCondition="Behaviour != ELimenLoadingScreenBehaviour::Persistent", ForceUnits="Seconds"))
	float MinimumDisplayTime;
	
	/**
	 * @brief Empty means "any key".
	 */
	UPROPERTY(EditDefaultsOnly, meta=(EditCondition="Behaviour != ELimenLoadingScreenBehaviour::Timed"))
	TSet<FKey> KeysToDismiss;
};
