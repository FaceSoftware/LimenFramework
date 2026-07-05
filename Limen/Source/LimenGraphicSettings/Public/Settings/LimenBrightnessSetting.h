// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenSetting.h"
#include "LimenBrightnessSetting.generated.h"


struct FPostProcessSettings;

USTRUCT(BlueprintType)
struct FUserBrightnessData
{
	GENERATED_BODY()
	
	FUserBrightnessData() = default;

	UPROPERTY(BlueprintReadWrite, SaveGame)
	float HighToneValue = 1.f;
	UPROPERTY(BlueprintReadOnly)
	FVector2D HighToneLimits = FVector2D(0.5f, 2.f);

	UPROPERTY(BlueprintReadWrite, SaveGame)
	float LowToneValue = 1.f;
	UPROPERTY(BlueprintReadOnly)
	FVector2D LowToneLimits = FVector2D(0.f, 1.5f);
};

/**
 * 
 */
UCLASS()
class LIMENGRAPHICSETTINGS_API ULimenBrightnessSetting : public ULimenSetting, public Limen::ModularSettings::TLimenSettingInterface<FUserBrightnessData>
{
	GENERATED_BODY()

public:
	ULimenBrightnessSetting();
	virtual void SetDefaults() override;
	
#pragma region TLimenSettingInterface
	
	virtual bool SetNewValue(const FUserBrightnessData& NewValue) override;
	virtual bool IsValueValid(const FUserBrightnessData& Test) override;
	virtual const TArray<FUserBrightnessData>& GetSettingValues() const & override final;
	virtual FUserBrightnessData GetCurrentValue() const override final;
	virtual FUserBrightnessData GetAppliedValue() const override final;
	
#pragma endregion
	
#pragma region ILimenSaveObjectInterface
	
	virtual void PostDataLoaded() override final;
	
#pragma endregion
	
protected:
	UPROPERTY(EditAnywhere, Category="Brightness Setting")
	FUserBrightnessData DefaultValue;
	
	virtual void StoreAppliedValueFromCurrentValue() override;
	virtual void ApplySettingImplementation(const bool bUserRequest) override;
	virtual void SetDefaultValueImplementation() override;

private:
	UPROPERTY(SaveGame)
	FUserBrightnessData AppliedValue;
	FUserBrightnessData CurrentValue;

	void PostProcessSettingEvaluate(FPostProcessSettings& Settings) const;
};
