// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenSetting.h"
#include "LimenBrightnessSetting.generated.h"


struct FPostProcessSettings;

/** User-adjustable high- and low-tone brightness values and their limits. */
USTRUCT(BlueprintType)
struct FUserBrightnessData
{
	GENERATED_BODY()
	
	FUserBrightnessData() = default;

	/** Current high-tone brightness multiplier. */
	UPROPERTY(BlueprintReadWrite, SaveGame)
	float HighToneValue = 1.f;
	/** Minimum and maximum allowed high-tone multipliers. */
	UPROPERTY(BlueprintReadOnly)
	FVector2D HighToneLimits = FVector2D(0.5f, 2.f);

	/** Current low-tone brightness multiplier. */
	UPROPERTY(BlueprintReadWrite, SaveGame)
	float LowToneValue = 1.f;
	/** Minimum and maximum allowed low-tone multipliers. */
	UPROPERTY(BlueprintReadOnly)
	FVector2D LowToneLimits = FVector2D(0.f, 1.5f);
};

/** Stores brightness adjustments and applies them through post-process settings. */
UCLASS()
class LIMENGRAPHICSETTINGS_API ULimenBrightnessSetting : public ULimenSetting, public Limen::ModularSettings::TLimenSettingInterface<FUserBrightnessData>
{
	GENERATED_BODY()

public:
	/** Creates the brightness setting. */
	ULimenBrightnessSetting();
	/** Initializes the default brightness values. */
	virtual void SetDefaults() override;
	
#pragma region TLimenSettingInterface
	
	/** Sets the requested brightness values when they pass validation. */
	virtual bool SetNewValue(const FUserBrightnessData& NewValue) override;
	/** Checks whether both requested tone values are within their configured limits. */
	virtual bool IsValueValid(const FUserBrightnessData& Test) override;
	/** Returns the available brightness values. */
	virtual const TArray<FUserBrightnessData>& GetSettingValues() const & override final;
	/** Returns the currently selected brightness values. */
	virtual FUserBrightnessData GetCurrentValue() const override final;
	/** Returns the brightness values currently applied. */
	virtual FUserBrightnessData GetAppliedValue() const override final;
	
#pragma endregion
	
#pragma region ILimenSaveObjectInterface
	
	/** Restores saved brightness data after loading. */
	virtual void PostDataLoaded() override final;
	
#pragma endregion
	
protected:
	/** Brightness data used when resetting this setting to its default. */
	UPROPERTY(EditAnywhere, Category="Brightness Setting")
	FUserBrightnessData DefaultValue;
	
	/** Records the values confirmed as applied. */
	virtual void StoreAppliedValueFromCurrentValue() override;
	/** Applies the current brightness values to post-process evaluation. */
	virtual void ApplySettingImplementation(const bool bUserRequest) override;
	/** Sets the current brightness values to the configured default. */
	virtual void SetDefaultValueImplementation() override;

private:
	/** Brightness values persisted as the applied state. */
	UPROPERTY(SaveGame)
	FUserBrightnessData AppliedValue;
	/** Brightness values selected by the user. */
	FUserBrightnessData CurrentValue;

	/** Applies the selected brightness data to the post-process settings. */
	void PostProcessSettingEvaluate(FPostProcessSettings& Settings) const;
};
