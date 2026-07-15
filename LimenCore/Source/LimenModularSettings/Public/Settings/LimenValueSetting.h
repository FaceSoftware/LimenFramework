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
	ULimenValueSetting();
	virtual void SetDefaults() override;
	
	float GetMinValuePerChange() const;
	int32 GetDecimalCount() const;
	
#pragma region TLimenSettingInterface
	
	UFUNCTION(BlueprintCallable, Category="Limen Modular Settings|Settings|Value Setting")
	virtual bool SetNewValue(const float& NewValue) override;
	UFUNCTION(BlueprintCallable, Category="Limen Modular Settings|Settings|Value Setting")
	virtual bool IsValueValid(const float& Test) override;
	UFUNCTION(BlueprintCallable, Category="Limen Modular Settings|Settings|Value Setting")
	virtual const TArray<float>& GetSettingValues() const & override final;
	UFUNCTION(BlueprintCallable, Category="Limen Modular Settings|Settings|Value Setting")
	virtual float GetCurrentValue() const override final;
	UFUNCTION(BlueprintCallable, Category="Limen Modular Settings|Settings|Value Setting")
	virtual float GetAppliedValue() const override final;
	
#pragma endregion
	
#pragma region ILimenSaveObjectInterface
	
	virtual void PostDataLoaded() override final;
	
#pragma endregion

protected:
	/**
	 * @brief Use index 0 for the minimum value and index 1 for the max value.
	 */
	UPROPERTY(EditAnywhere)
	TArray<float> ValueRange;
	UPROPERTY(EditAnywhere)
	float DefaultSettingValue;

	UPROPERTY(EditAnywhere, meta=(ClampMin="0"))
	int32 DecimalsDisplayed;
	
	virtual void StoreAppliedValueFromCurrentValue() override final;
	virtual void SetDefaultValueImplementation() override;
	
private:	
	float CurrentSettingValue;
	float AppliedSettingValue;

	// For serialization.
	// A float doesn't override its value after loading if it's 0, don't know why...
	// This behavior might already be fixed.
	UPROPERTY(SaveGame)
	FString StringValue;

	float MinValuePerChange;
};
