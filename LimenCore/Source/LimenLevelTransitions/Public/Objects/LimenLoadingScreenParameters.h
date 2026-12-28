// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "UMG/LimenLoadingScreenWidget.h"
#include "LimenLoadingScreenParameters.generated.h"


/**
 * @brief How a loading screen is allowed to disappear.
 */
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

/**
 * @brief Data asset describing how a loading screen behaves for a given world.
 * Configures the widget class, display behaviour, minimum display time and dismiss keys.
 */
UCLASS(Blueprintable, NotBlueprintType)
class LIMENLEVELTRANSITIONS_API ULimenLoadingScreenParameters : public UDataAsset
{
	GENERATED_BODY()

public:	
	/** @brief Constructor with sensible defaults: timed behaviour, 3 second minimum, space bar to dismiss. */
	ULimenLoadingScreenParameters() : LoadingScreenWidget(nullptr), Behaviour(ELimenLoadingScreenBehaviour::Timed),
	                                  MinimumDisplayTime(3.f), PostCompleteDisplayTime(0.f), KeysToDismiss({EKeys::SpaceBar})
	{
	}
	
	/**
	 * @brief Loads and returns the loading screen widget class.
	 * @return The configured widget class, or nullptr if none is set or loading fails.
	 */
	TSubclassOf<ULimenLoadingScreenWidget> GetLoadingScreenWidgetClass() const
	{
		return LoadingScreenWidget.LoadSynchronous();
	}
	
	/** @brief Returns the display behaviour of this loading screen. */
	ELimenLoadingScreenBehaviour GetLoadingScreenBehaviour() const
	{
		return Behaviour;
	}
	
	/** @brief Returns whether the user can ever dismiss this loading screen (i.e. it is not Timed). */
	bool CanEverBeDismissed() const
	{
		return Behaviour != ELimenLoadingScreenBehaviour::Timed;
	}

	/** @brief Returns the minimum time, in seconds, the loading screen must stay visible. */
	float GetMinimumDisplayTimeSeconds() const
	{
		return MinimumDisplayTime;
	}
	
	/** @brief Returns the extra display time applied after loading work completes. */
	float GetPostCompleteDisplayTime() const
	{
		return PostCompleteDisplayTime;
	}
	
	/** @brief Returns the keys that dismiss this loading screen; empty means any key. */
	const TSet<FKey>& GetKeysToDismiss() const
	{
		return KeysToDismiss;
	}
	
protected:
	/** @brief Widget class displayed while loading; loaded synchronously when requested. */
	UPROPERTY(EditDefaultsOnly)
	TSoftClassPtr<ULimenLoadingScreenWidget> LoadingScreenWidget;
	
	/** @brief How the loading screen is dismissed (timed, dismissable or persistent). */
	UPROPERTY(EditDefaultsOnly)
	ELimenLoadingScreenBehaviour Behaviour;
	
	/** @brief Minimum time, in seconds, the loading screen must stay visible. */
	UPROPERTY(EditDefaultsOnly, meta=(EditCondition="Behaviour != ELimenLoadingScreenBehaviour::Persistent", ForceUnits="Seconds"))
	float MinimumDisplayTime;
	
	/** @brief Extra time, in seconds, the loading screen stays visible after loading work completes. */
	UPROPERTY(EditDefaultsOnly, meta=(ClampMin="0", ForceUnits="Seconds"))
	float PostCompleteDisplayTime;
	
	/**
	 * @brief Empty means "any key".
	 */
	UPROPERTY(EditDefaultsOnly, meta=(EditCondition="Behaviour != ELimenLoadingScreenBehaviour::Timed"))
	TSet<FKey> KeysToDismiss;
};
