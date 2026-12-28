// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "LimenSetting.h"
#include "LimenValueSetting.generated.h"


/**
 * Base class for a ranged value setting (egg. volume usually is set from 0 to 100)
 */
UCLASS(Abstract, Blueprintable, BlueprintType)
class LIMENMODULARSETTINGS_API ULimenValueSetting : public ULimenSetting, public Limen::ModularSettings::TLimenSettingInterface<float>
{
	GENERATED_BODY()

public:
	/** Constructs the ranged value setting with default range state. */
	ULimenValueSetting();
	/** Initializes default values and derived range metadata. */
	virtual void SetDefaults() override;
	
	/** Returns the smallest allowed increment between values. */
	float GetMinValuePerChange() const;
	/** Returns the number of decimal places shown for values. */
	int32 GetDecimalCount() const;
	
#pragma region TLimenSettingInterface
	
	UFUNCTION(BlueprintCallable, Category="Limen Modular Settings|Settings|Value Setting")
	/** Sets the value if it passes editability and range validation. */
	virtual bool SetNewValue(const float& NewValue) override;
	UFUNCTION(BlueprintCallable, Category="Limen Modular Settings|Settings|Value Setting")
	/** Returns whether Test lies within the configured range. */
	virtual bool IsValueValid(const float& Test) override;
	UFUNCTION(BlueprintCallable, Category="Limen Modular Settings|Settings|Value Setting")
	/** Returns the discrete set of values exposed by this setting. */
	virtual const TArray<float>& GetSettingValues() const & override final;
	UFUNCTION(BlueprintCallable, Category="Limen Modular Settings|Settings|Value Setting")
	/** Returns the current value. */
	virtual float GetCurrentValue() const override final;
	UFUNCTION(BlueprintCallable, Category="Limen Modular Settings|Settings|Value Setting")
	/** Returns the value last applied to the system. */
	virtual float GetAppliedValue() const override final;
	
#pragma endregion
	
	/** Reapplies the applied value while keeping the pending value. */
	virtual void ReapplySetting() override final;
	
#pragma region ILimenSaveObjectInterface
	
	/** Restores runtime values and validates the loaded value after deserialization. */
	virtual void PostDataLoaded() override;
	
#pragma endregion

protected:
	/**
	 * @brief Use index 0 for the minimum value and index 1 for the max value.
	 */
	UPROPERTY(EditAnywhere)
	TArray<float> ValueRange;
	/** Default value selected when the setting is reset. */
	UPROPERTY(EditAnywhere)
	float DefaultSettingValue;

	/** Number of decimal places displayed by widgets for this setting. */
	UPROPERTY(EditAnywhere, meta=(ClampMin="0"))
	int32 DecimalsDisplayed;
	
	/** @brief Copies the current numeric value into applied and serialized state. */
	virtual void StoreAppliedValueFromCurrentValue() override final;
	/** @brief Sets the current numeric value to the configured default. */
	virtual void SetDefaultValueImplementation() override;
	
private:	
	/** Current configured value. */
	float CurrentSettingValue;
	/** Value most recently applied to the system. */
	float AppliedSettingValue;

	// For serialization.
	// A float doesn't override its value after loading if it's 0, don't know why...
	// This behavior might already be fixed.
	UPROPERTY(SaveGame)
	/** String-backed serialized representation of the current value. */
	FString StringValue;

	/** Smallest supported increment, derived from range and displayed precision. */
	float MinValuePerChange;
};
