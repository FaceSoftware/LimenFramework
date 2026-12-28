// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/World.h"
#include "LimenStorageSubsystem.h"
#include "GameFramework/PlayerController.h"
#include "Settings/LimenSetting.h"
#include "LimenModularSettingsSubsystem.generated.h"


class ULimenModularSettingsSubsystemDeveloperSettings;
class ULimenSettingsSaveData;

/**
 * @brief Subsystem responsible for managing, retrieving, and resetting modular configuration settings for local players.
 */
UCLASS(Abstract, BlueprintType)
class LIMENMODULARSETTINGS_API ULimenModularSettingsSubsystem : public ULimenLocalPlayerStorageSubsystem
{
	GENERATED_BODY()

public:
	/** Broadcast when the current player controller changes. */
	DECLARE_MULTICAST_DELEGATE_OneParam(FPlayerControllerChangedDelegate, APlayerController* /* PlayerController */)
	FPlayerControllerChangedDelegate OnPlayerControllerChanged;
	/** Broadcast when the current player pawn changes. */
	DECLARE_MULTICAST_DELEGATE_OneParam(FPawnChangedDelegate, APawn* /* Pawn */)
	FPawnChangedDelegate OnPawnChanged;

	/** Broadcast when a managed setting is updated. */
	Limen::ModularSettings::FLimenSettingInterface::FSettingUpdated OnSettingUpdated; 

	/** Initializes settings and subscribes to player-controller changes. */
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	/** Releases setting instances and event bindings. */
	virtual void Deinitialize() override;
	/** Returns whether this subsystem should exist for the given outer object. */
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	/** Updates the tracked controller and its pawn. */
	virtual void PlayerControllerChanged(APlayerController* NewPlayerController) override;

	/** Returns whether the specified setting class can currently be edited. */
	UFUNCTION(BlueprintCallable, Category="Limen|Modular Settings")
	bool CanEditSetting(const TSubclassOf<ULimenSetting>& Class) const;
	
	/** Resets every managed setting to its configured default value. */
	UFUNCTION(BlueprintCallable, Category="Limen|Modular Settings")
	void ResetAllToDefault();
	
	/** Resets the setting of the specified class to its configured default. */
	UFUNCTION(BlueprintCallable, Category="Limen|Modular Settings")
	void ResetSettingToDefault(const TSubclassOf<ULimenSetting>& Class);

	/** Returns the managed instance of the requested setting class, if present. */
	UFUNCTION(BlueprintCallable, Category="Limen|Modular Settings", meta=(DeterminesOutputType=Class))
	ULimenSetting* GetSetting(const TSubclassOf<ULimenSetting> Class) const;
	
	/** Returns the setting instance corresponding to T. */
	template<typename T = ULimenSetting>
	T* GetSetting()
	{
		static_assert(TIsDerivedFrom<T, ULimenSetting>::Value);
		return Cast<T>(GetSetting(T::StaticClass()));
	}
	
	/** Returns the currently tracked player controller cast to T. */
	template<typename T = APlayerController>
	T* GetCurrentPlayerController() const
	{
		static_assert(TIsDerivedFrom<T, APlayerController>::Value);
		return Cast<T>(CurrentPlayerController.Get());
	}
	
	/** Returns the pawn currently possessed by the tracked controller, cast to T. */
	template<typename T = APawn>
	T* GetCurrentPlayerControllerPawn() const
	{
		static_assert(TIsDerivedFrom<T, APawn>::Value);
		return Cast<T>(CurrentPawn.Get());
	}
	
	/** Determines whether storage is enabled while running in the editor. */
	virtual bool UseStorageInEditor() const PURE_VIRTUAL(ULimenModularSettingsSubsystem::UseStorageInEditor, return false; )
	
protected:
	/**
	 * Callback function invoked when the pawn possessed by the current player controller changes.
	 *
	 * @param OldPawn The previously possessed pawn.
	 * @param NewPawn The newly possessed pawn.
	 */
	UFUNCTION() virtual void PawnChanged(APawn* OldPawn, APawn* NewPawn);
	
	/**
	 * @brief Used to load the settings list into the 'Settings' variable.
	 * Needs to be implemented in a child class.
	 * It is recommended to load from a custom ULimenModularSettingsSubsystemDeveloperSettings-derived class but not mandatory.
	 * Called before loading the settings so we know which settings still exist.
	 */
	virtual void LoadDefaultSettingsList() PURE_VIRTUAL(ULimenModularSettingsSubsystem::LoadDefaultSettingsList);
	/** Handles a setting being applied and relays the update to subsystem listeners. */
	virtual void SettingApplied(const ULimenSetting* UpdatedSetting);
	
private:
	/** Player controller currently tracked by this subsystem. */
	TWeakObjectPtr<APlayerController> CurrentPlayerController;
	/** Pawn currently possessed by CurrentPlayerController. */
	TWeakObjectPtr<APawn> CurrentPawn;
};
