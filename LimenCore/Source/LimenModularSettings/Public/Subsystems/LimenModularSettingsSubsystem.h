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
 * Base class for settings subsystems. A settings subsystem is essentially a manager for a specific set of settings.
 * It handles things like saving them, their lifetime, and it should act as a wrapper for the settings.
 * It should not contain any specific information regarding a setting. 
 */
UCLASS(Abstract, BlueprintType)
class LIMENMODULARSETTINGS_API ULimenModularSettingsSubsystem : public ULimenLocalPlayerStorageSubsystem
{
	GENERATED_BODY()

public:
	DECLARE_MULTICAST_DELEGATE_OneParam(FPlayerControllerChangedDelegate, APlayerController* /* PlayerController */)
	FPlayerControllerChangedDelegate OnPlayerControllerChanged;
	DECLARE_MULTICAST_DELEGATE_OneParam(FPawnChangedDelegate, APawn* /* Pawn */)
	FPawnChangedDelegate OnPawnChanged;

	Limen::ModularSettings::FLimenSettingInterface::FSettingUpdated OnSettingUpdated; 

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void PlayerControllerChanged(APlayerController* NewPlayerController) override;

	UFUNCTION(BlueprintCallable, Category="Limen|Modular Settings")
	bool CanEditSetting(const TSubclassOf<ULimenSetting>& Class) const;
	
	UFUNCTION(BlueprintCallable, Category="Limen|Modular Settings")
	void ResetAllToDefault();
	
	UFUNCTION(BlueprintCallable, Category="Limen|Modular Settings")
	void ResetSettingToDefault(const TSubclassOf<ULimenSetting>& Class);

	UFUNCTION(BlueprintCallable, Category="Limen|Modular Settings", meta=(DeterminesOutputType=Class))
	ULimenSetting* GetSetting(const TSubclassOf<ULimenSetting> Class) const;
	
	template<typename T = APlayerController>
	T* GetCurrentPlayerController() const
	{
		static_assert(TIsDerivedFrom<T, APlayerController>::Value);
		return Cast<T>(CurrentPlayerController.Get());
	}
	
	template<typename T = APawn>
	T* GetCurrentPlayerControllerPawn() const
	{
		static_assert(TIsDerivedFrom<T, APawn>::Value);
		return Cast<T>(CurrentPawn.Get());
	}
	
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
	virtual void SettingUpdated(const ULimenSetting* UpdatedSetting);
	
private:
	TWeakObjectPtr<APlayerController> CurrentPlayerController;
	TWeakObjectPtr<APawn> CurrentPawn;
};
