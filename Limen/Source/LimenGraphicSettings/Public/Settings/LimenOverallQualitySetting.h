// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenSelectionSetting.h"
#include "Utils/BlueprintUtils.h"
#include "LimenOverallQualitySetting.generated.h"


USTRUCT()
struct FOverallQualitySettingDefinition
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere)
	FName Id;
	UPROPERTY(EditAnywhere)
	FBPQualityLevels QualityLevels;
};


/**
 * 
 */
UCLASS()
class LIMENGRAPHICSETTINGS_API ULimenOverallQualitySetting : public ULimenSelectionSetting
{
	GENERATED_BODY()
	
public:
	static constexpr TCHAR DiscardUnusedQualityCVarName[] = TEXT("r.DiscardUnusedQuality");
	
	ULimenOverallQualitySetting();
	virtual void SetDefaults() override;

protected:
	UPROPERTY(EditAnywhere, Category="Overall Quality Setting")
	FOverallQualitySettingDefinition LowQualityLevels;
	UPROPERTY(EditAnywhere, Category="Overall Quality Setting")
	FOverallQualitySettingDefinition MediumQualityLevels;
	UPROPERTY(EditAnywhere, Category="Overall Quality Setting")
	FOverallQualitySettingDefinition HighQualityLevels;
	UPROPERTY(EditAnywhere, Category="Overall Quality Setting")
	FOverallQualitySettingDefinition EpicQualityLevels;
	UPROPERTY(EditAnywhere, Category="Overall Quality Setting")
	bool bUseCinematicQualityLevel;
	UPROPERTY(EditAnywhere, Category="Overall Quality Setting", meta=(EditCondition="bUseCinematicQualityLevel"))
	FOverallQualitySettingDefinition CinematicQualityLevels;
	
	
	virtual void ApplySettingImplementation(bool bUserRequest) override;

private:	
	EBPQualityLevel UnFormatQualitySetting(const FName& SelectionId) const;
	FBPQualityLevels GetDesiredQualityLevels(EBPQualityLevel Level) const;
};
