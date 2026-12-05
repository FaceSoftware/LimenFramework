// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "LimenStorageItem.h"
#include "HAL/IConsoleManager.h"
#include "Interfaces/SettingInterfaces.h"
#include "LimenSetting.generated.h"


class ULimenModularSettingsSubsystem;
class ULimenRecurrentAction;

/**
 * Abstract base class for a setting.
 * A setting can be anything the user can change like Resolution, WindowMode, etc.
 * This class focuses on settings initialization and setup.
 */
UCLASS(Abstract, NotBlueprintable, BlueprintType)
class LIMENMODULARSETTINGS_API ULimenSetting : public ULimenStorageItem, public Limen::ModularSettings::FLimenSettingInterface
{
	GENERATED_BODY()
	
public:
	FSettingUpdated OnSettingPossibleValuesUpdated;
	FSettingUpdated OnSettingUpdated;
	FSettingUpdated OnSettingApplied;
	FSettingUpdated OnSettingEditableStateChanged;
	
	static constexpr TCHAR InvalidSelectionApplyAttemptMessage[] = TEXT("Attempted to apply invalid selection. Ensure proper validation is in place.");
	
	ULimenSetting();
	
	void InitializeSetting(ULimenModularSettingsSubsystem* InOwnerSubsystem);
	/**
	 * @brief Function called by the owning subsystem once it has initialized all settings.
	 * Useful for binding events when this setting depends on another.
	 * This should be only called by the subsystem.
	 * @param ModularSettingsSubsystem The subsystem that initialized this setting.
	 */
	virtual void NotifySubsystemInitialized(ULimenModularSettingsSubsystem* ModularSettingsSubsystem);
	/**
	 * @brief Gets the subsystem which this setting belongs to.
	 * @tparam SubsystemClass The class of the subsystem.
	 * @return A pointer to the subsystem.
	 */
	template<typename SubsystemClass = ULimenModularSettingsSubsystem>
	SubsystemClass* GetOwnerSubsystem() const
	{
		static_assert(TIsDerivedFrom<SubsystemClass, ULimenModularSettingsSubsystem>::Value);
		SubsystemClass* Subsystem = CastChecked<SubsystemClass>(OwnerSubsystem.Get());
		return Subsystem;
	}
	const FText& GetDescription() const;
	
#pragma region FLimenSettingInterface
	
	virtual FSettingUpdated& GetOnSettingPossibleValuesUpdated() & override final;
	virtual FSettingUpdated& GetOnSettingUpdated() & override final;
	virtual FSettingUpdated& GetOnSettingApplied() & override final;
	virtual FSettingUpdated& GetOnSettingEditableStateChanged() & override final;
	
	UFUNCTION(BlueprintCallable, Category="Limen Modular Settings|Settings")
	virtual bool CanEdit() const override;
	UFUNCTION(BlueprintCallable, Category="Limen Modular Settings|Settings")
	virtual bool ShouldReApplyOnPlayerControllerChange() const override;
	UFUNCTION(BlueprintCallable, Category="Limen Modular Settings|Settings")
	virtual bool ShouldReApplyOnPawnChange() const override;
	UFUNCTION(BlueprintCallable, Category="Limen Modular Settings|Settings")
	virtual void ApplySetting(bool bUserRequest = false) override final;
	UFUNCTION(BlueprintCallable, Category="Limen Modular Settings|Settings")
	virtual bool IsApplied() const override final;
	UFUNCTION(BlueprintCallable, Category="Limen Modular Settings|Settings")
	virtual void SetDefaults() override;
	UFUNCTION(BlueprintCallable, Category="Limen Modular Settings|Settings")
	virtual void SetDefaultValue() override final;
	
#pragma endregion
	
#pragma region ILimenSaveObjectInterface
	
	virtual void PostDataLoaded() override;
	virtual bool ShouldLoadData() const override;
	
#pragma endregion
	
protected:
	void MarkUnapplied() { bIsApplied = false; }

	UPROPERTY(EditAnywhere, Category="Setting")
	FText Description;
	
	virtual void StoreAppliedValueFromCurrentValue() PURE_VIRTUAL(ULimenSetting::StoreAppliedValueFromCurrentValue)
	
	virtual void ApplySettingImplementation(const bool bUserRequest) PURE_VIRTUAL(ULimenSetting::ApplySettingImplementation)
	virtual void SetDefaultValueImplementation() PURE_VIRTUAL(ULimenSetting::SetDefaultValueImplementation)

private:
	TWeakObjectPtr<ULimenModularSettingsSubsystem> OwnerSubsystem;
	bool bHasInitialized;
	bool bShouldLoadData;
	bool bIsApplied = false;
};
