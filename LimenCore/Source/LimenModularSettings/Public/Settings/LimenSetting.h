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
	/** @brief Broadcast when the available values of this setting change. */
	FSettingUpdated OnSettingPossibleValuesUpdated;
	/** @brief Broadcast when the current setting value changes. */
	FSettingUpdated OnSettingUpdated;
	/** @brief Broadcast when the setting is applied. */
	FSettingUpdated OnSettingApplied;
	/** @brief Broadcast when the setting's editability changes. */
	FSettingUpdated OnSettingEditableStateChanged;
	
	/** @brief Diagnostic message used when applying an invalid selection. */
	static constexpr TCHAR InvalidSelectionApplyAttemptMessage[] = TEXT("Attempted to apply invalid selection. Ensure proper validation is in place.");
	
	/** @brief Constructs the setting and initializes its default state. */
	ULimenSetting();

	/** @brief Initializes this setting and associates it with its owning subsystem. */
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
	/** @brief Returns the localized description shown for this setting. */
	const FText& GetDescription() const;
	
#pragma region FLimenSettingInterface
	
	/** @brief Returns the delegate notified when possible values change. */
	virtual FSettingUpdated& GetOnSettingPossibleValuesUpdated() & override final;
	/** @brief Returns the delegate notified when the current value changes. */
	virtual FSettingUpdated& GetOnSettingUpdated() & override final;
	/** @brief Returns the delegate notified when the setting is applied. */
	virtual FSettingUpdated& GetOnSettingApplied() & override final;
	/** @brief Returns the delegate notified when editability changes. */
	virtual FSettingUpdated& GetOnSettingEditableStateChanged() & override final;
	
	UFUNCTION(BlueprintCallable, Category="Limen Modular Settings|Settings")
	/** @brief Returns whether this setting can currently be edited. */
	virtual bool CanEdit() const override;
	UFUNCTION(BlueprintCallable, Category="Limen Modular Settings|Settings")
	/** @brief Returns whether the value should be reapplied when the player controller changes. */
	virtual bool ShouldReApplyOnPlayerControllerChange() const override;
	UFUNCTION(BlueprintCallable, Category="Limen Modular Settings|Settings")
	/** @brief Returns whether the value should be reapplied when the pawn changes. */
	virtual bool ShouldReApplyOnPawnChange() const override;
	UFUNCTION(BlueprintCallable, Category="Limen Modular Settings|Settings")
	/** @brief Applies the current value, optionally marking it as a user request. */
	virtual void ApplySetting(bool bUserRequest = false) override final;
	/**
	 * @brief Pushes the applied value to its target again, keeping pending edits.
	 * Does not broadcast OnSettingApplied, so nothing gets saved.
	 */
	virtual void ReapplySetting();
	UFUNCTION(BlueprintCallable, Category="Limen Modular Settings|Settings")
	/** @brief Returns whether the current value matches the last applied value. */
	virtual bool IsApplied() const override final;
	UFUNCTION(BlueprintCallable, Category="Limen Modular Settings|Settings")
	/** @brief Initializes setting-specific default values. */
	virtual void SetDefaults() override;
	UFUNCTION(BlueprintCallable, Category="Limen Modular Settings|Settings")
	/** @brief Sets the current value to its configured default. */
	virtual void SetDefaultValue() override final;
	
#pragma endregion
	
#pragma region ILimenSaveObjectInterface
	
	/** @brief Reconciles the setting after its saved data has loaded. */
	virtual void PostDataLoaded() override;
	/** @brief Returns whether saved data should be loaded for this setting. */
	virtual bool ShouldLoadData() const override;
	
#pragma endregion
	
protected:
	/** @brief Marks the current value as differing from the last applied value. */
	void MarkUnapplied() { bIsApplied = false; }

	/** @brief Localized description presented for this setting. */
	UPROPERTY(EditAnywhere, Category="Setting")
	FText Description;
	
	/** @brief Copies the current setting value into the applied-value state. */
	virtual void StoreAppliedValueFromCurrentValue() PURE_VIRTUAL(ULimenSetting::StoreAppliedValueFromCurrentValue)

	/** @brief Applies the derived setting value to its external target. */
	virtual void ApplySettingImplementation(const bool bUserRequest) PURE_VIRTUAL(ULimenSetting::ApplySettingImplementation)
	/** @brief Sets the derived setting's current value to its configured default. */
	virtual void SetDefaultValueImplementation() PURE_VIRTUAL(ULimenSetting::SetDefaultValueImplementation)

private:
	/** @brief Subsystem that owns and manages this setting. */
	TWeakObjectPtr<ULimenModularSettingsSubsystem> OwnerSubsystem;
	/** @brief Whether initialization has already run for this instance. */
	bool bHasInitialized;
	/** @brief Whether this setting is currently eligible to load saved data. */
	bool bShouldLoadData;
	/** @brief Whether the current value matches the last applied value. */
	bool bIsApplied = false;
};
