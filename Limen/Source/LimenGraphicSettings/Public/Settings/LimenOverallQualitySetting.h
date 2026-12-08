// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenSelectionSetting.h"
#include "Utils/BlueprintUtils.h"
#include "LimenOverallQualitySetting.generated.h"


/** Quality preset identifier paired with the engine quality-level values it sets. */
USTRUCT()
struct FOverallQualitySettingDefinition
{
	GENERATED_BODY()
	
	/** Identifier used to select this quality preset. */
	UPROPERTY(EditAnywhere)
	FName Id;
	/** Engine quality levels configured by this preset. */
	UPROPERTY(EditAnywhere)
	FBPQualityLevels QualityLevels;
};


/** Applies an overall graphics-quality preset to the engine quality levels. */
UCLASS()
class LIMENGRAPHICSETTINGS_API ULimenOverallQualitySetting : public ULimenSelectionSetting
{
	GENERATED_BODY()
	
public:
	/** Name of the engine console variable that controls unused quality levels. */
	static constexpr TCHAR DiscardUnusedQualityCVarName[] = TEXT("r.DiscardUnusedQuality");
	
	/** Creates the overall-quality setting. */
	ULimenOverallQualitySetting();
	/** Populates the configured quality presets. */
	virtual void SetDefaults() override;

protected:
	/** Quality levels applied by the low preset. */
	UPROPERTY(EditAnywhere, Category="Overall Quality Setting")
	FOverallQualitySettingDefinition LowQualityLevels;
	/** Quality levels applied by the medium preset. */
	UPROPERTY(EditAnywhere, Category="Overall Quality Setting")
	FOverallQualitySettingDefinition MediumQualityLevels;
	/** Quality levels applied by the high preset. */
	UPROPERTY(EditAnywhere, Category="Overall Quality Setting")
	FOverallQualitySettingDefinition HighQualityLevels;
	/** Quality levels applied by the epic preset. */
	UPROPERTY(EditAnywhere, Category="Overall Quality Setting")
	FOverallQualitySettingDefinition EpicQualityLevels;
	/** Whether to expose the cinematic preset. */
	UPROPERTY(EditAnywhere, Category="Overall Quality Setting")
	bool bUseCinematicQualityLevel;
	/** Quality levels applied by the optional cinematic preset. */
	UPROPERTY(EditAnywhere, Category="Overall Quality Setting", meta=(EditCondition="bUseCinematicQualityLevel"))
	FOverallQualitySettingDefinition CinematicQualityLevels;
	
	
	/** Applies the selected quality preset. */
	virtual void ApplySettingImplementation(bool bUserRequest) override;

private:
	/** Converts a preset identifier into an engine quality-level enum. */
	EBPQualityLevel UnFormatQualitySetting(const FName& SelectionId) const;
	/** Returns the configured engine quality levels for a preset. */
	FBPQualityLevels GetDesiredQualityLevels(EBPQualityLevel Level) const;
};
