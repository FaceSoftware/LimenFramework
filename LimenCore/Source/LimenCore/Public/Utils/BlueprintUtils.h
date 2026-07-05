// Copyright FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Scalability.h"
#include "BlueprintUtils.generated.h"


UENUM()
enum class EDynamicParameterType : uint8
{
	Float,
	Int,
	String,
};

/**
 * 
 */
USTRUCT(BlueprintType)
struct LIMENCORE_API FDynamicParameter
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FName Id;
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FText DisplayName;
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	EDynamicParameterType Type = EDynamicParameterType::String;
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FString DefaultValue;
};


UENUM()
enum class EBPQualityLevel : uint8
{
	Low			= 0,
	Medium		= 1,
	High		= 2,
	Epic		= 3,
	Cinematic	= 4,
};


USTRUCT(DisplayName="Quality Levels")
struct FBPQualityLevels
{
	GENERATED_BODY()
	
	FBPQualityLevels() : ResolutionQuality(0.f), ViewDistanceQuality(0), AntiAliasingQuality(0), ShadowQuality(0),
	                     GlobalIlluminationQuality(0),
	                     ReflectionQuality(0),
	                     PostProcessQuality(0),
	                     TextureQuality(0),
	                     EffectsQuality(0),
	                     FoliageQuality(0),
	                     ShadingQuality(0), LandscapeQuality(0)
	{
	}

	UPROPERTY(EditAnywhere)
	float ResolutionQuality;
	UPROPERTY(EditAnywhere)
	int32 ViewDistanceQuality;
	UPROPERTY(EditAnywhere)
	int32 AntiAliasingQuality;
	UPROPERTY(EditAnywhere)
	int32 ShadowQuality;
	UPROPERTY(EditAnywhere)
	int32 GlobalIlluminationQuality;
	UPROPERTY(EditAnywhere)
	int32 ReflectionQuality;
	UPROPERTY(EditAnywhere)
	int32 PostProcessQuality;
	UPROPERTY(EditAnywhere)
	int32 TextureQuality;
	UPROPERTY(EditAnywhere)
	int32 EffectsQuality;
	UPROPERTY(EditAnywhere)
	int32 FoliageQuality;
	UPROPERTY(EditAnywhere)
	int32 ShadingQuality;
	UPROPERTY(EditAnywhere)
	int32 LandscapeQuality;

	static FBPQualityLevels MakeFromQualityLevel(const EBPQualityLevel Level)
	{
		Scalability::FQualityLevels Quality;
		Quality.SetFromSingleQualityLevel(static_cast<int32>(Level));
		return FromRawStruct(Quality);
	}
	Scalability::FQualityLevels ToRawStruct() const
	{
		Scalability::FQualityLevels Out;
		Out.ResolutionQuality			= ResolutionQuality;
		Out.ViewDistanceQuality			= ViewDistanceQuality;
		Out.AntiAliasingQuality			= AntiAliasingQuality;
		Out.ShadowQuality				= ShadowQuality;
		Out.GlobalIlluminationQuality	= GlobalIlluminationQuality;
		Out.ReflectionQuality			= ReflectionQuality;
		Out.PostProcessQuality			= PostProcessQuality;
		Out.TextureQuality				= TextureQuality;
		Out.EffectsQuality				= EffectsQuality;
		Out.FoliageQuality				= FoliageQuality;
		Out.ShadingQuality				= ShadingQuality;
		Out.LandscapeQuality			= LandscapeQuality;
		return Out;
	}
	static FBPQualityLevels FromRawStruct(const Scalability::FQualityLevels& RawStruct)
	{
		FBPQualityLevels Out;
		Out.ResolutionQuality			= RawStruct.ResolutionQuality;
		Out.ViewDistanceQuality			= RawStruct.ViewDistanceQuality;
		Out.AntiAliasingQuality			= RawStruct.AntiAliasingQuality;
		Out.ShadowQuality				= RawStruct.ShadowQuality;
		Out.GlobalIlluminationQuality	= RawStruct.GlobalIlluminationQuality;
		Out.ReflectionQuality			= RawStruct.ReflectionQuality;
		Out.PostProcessQuality			= RawStruct.PostProcessQuality;
		Out.TextureQuality				= RawStruct.TextureQuality;
		Out.EffectsQuality				= RawStruct.EffectsQuality;
		Out.FoliageQuality				= RawStruct.FoliageQuality;
		Out.ShadingQuality				= RawStruct.ShadingQuality;
		Out.LandscapeQuality			= RawStruct.LandscapeQuality;
		return Out;
	}
};
