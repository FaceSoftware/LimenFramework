// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "LimenString.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "LimenGraphicSettingsLibrary.generated.h"


/**
 * @brief Canonical display strings for graphics settings options.
 */
namespace LimenSettings
{
	/** @brief Display names for the available quality levels. */
	namespace QualityLevels
	{
		static const FText Low = FText::FromString(TEXT("Low"));
		static const FText Medium = FText::FromString(TEXT("Medium"));
		static const FText High = FText::FromString(TEXT("High"));
		static const FText Epic = FText::FromString(TEXT("Epic"));
		static const FText Cinematic = FText::FromString(TEXT("Cinematic"));
		static const FText Custom = FText::FromString(TEXT("Custom"));
	}

	/** @brief Display names for the available window modes. */
	namespace WindowModes
	{
		static const FText Fullscreen = FText::FromString(TEXT("Fullscreen"));
		static const FText WindowedFullscreen = FText::FromString(TEXT("Windowed Fullscreen"));
		static const FText Windowed = FText::FromString(TEXT("Windowed"));
	}
}

/**
 * @brief Blueprint-friendly wrapper around a screen resolution, pairing the numeric size with its "WxH" text form.
 */
USTRUCT(BlueprintType)
struct FResolutionData
{
	GENERATED_BODY()

	/** @brief Constructs the data from a numeric resolution and builds its text representation. */
	explicit FResolutionData(const FIntPoint& InResolution)
	{
		Resolution = InResolution;
		ResolutionTextRepresentation = FString::Printf(TEXT("%dx%d"), Resolution.X, Resolution.Y);
	}

	/** @brief Parses a "WxH" string into a numeric resolution; expects the format produced by the text constructor. */
	explicit FResolutionData(const FString& InResolution)
	{
		int32 Index;
		InResolution.FindChar('x', Index);
		check(Index > 0)

		FString Width, Height;
		ULimenString::SplitStringAtIndex(InResolution, Index, Width, Height);

		// Make sure conversion was successful
		check(Width.IsNumeric())
		check(Height.IsNumeric())
		
		Resolution = FIntPoint(FCString::Atoi(*Width), FCString::Atoi(*Height));
		ResolutionTextRepresentation = InResolution;
	}

	/** @brief Textual representation of the resolution, e.g. "1920x1080". */
	UPROPERTY(BlueprintReadOnly)
	FString ResolutionTextRepresentation;

	/** @brief Returns the numeric resolution. */
	const FIntPoint& GetResolution() const
	{
		return Resolution;
	}

	/**
	 * @brief Marked public for UHT only. Not intended for use!
	 */
	FResolutionData() = default;

	/** @brief Numeric screen resolution in pixels. */
	UPROPERTY(BlueprintReadOnly)
	FIntPoint Resolution = FIntPoint(0);
};

/**
 * @brief Scalability quality levels, mirroring the integer values used by UGameUserSettings.
 */
UENUM(BlueprintType)
enum EQualityLevel
{
	/** @brief Quality has not been determined yet. */
	Undefined = -2,
	/** @brief User-defined custom quality. */
	Custom = -1,
	/** @brief Low quality preset. */
	Low = 0,
	/** @brief Medium quality preset. */
	Medium = 1,
	/** @brief High quality preset. */
	High = 2,
	/** @brief Epic quality preset. */
	Epic = 3,
	/** @brief Cinematic quality preset. */
	Cinematic = 4,
	/** @brief Sentinel marking the end of the valid range; hidden from pickers. */
	MAX UMETA(Hidden),
};

/**
 * @brief Blueprint-friendly wrapper around a quality level, pairing the enum value with its display text.
 */
USTRUCT(BlueprintType)
struct FQualityLevelData
{
	GENERATED_BODY()

	/** @brief Display name of the quality level, e.g. "High". */
	UPROPERTY(BlueprintReadOnly)

	FText LevelTextRepresentation;

	/** @brief Constructs the data from an integer scalability level and resolves its display text. */
	explicit FQualityLevelData(const int32 InLevel)
	{
		switch (InLevel)
		{
		case 0:
			LevelTextRepresentation = LimenSettings::QualityLevels::Low;
			Level = EQualityLevel::Low;
			break;

		case 1:
			LevelTextRepresentation = LimenSettings::QualityLevels::Medium;
			Level = EQualityLevel::Medium;
			break;

		case 2:
			LevelTextRepresentation = LimenSettings::QualityLevels::High;
			Level = EQualityLevel::High;
			break;

		case 3:
			LevelTextRepresentation = LimenSettings::QualityLevels::Epic;
			Level = EQualityLevel::Epic;
			break;

		case 4:
			LevelTextRepresentation = LimenSettings::QualityLevels::Cinematic;
			Level = EQualityLevel::Cinematic;
			break;

		case -1:
			LevelTextRepresentation = LimenSettings::QualityLevels::Custom;
			Level = EQualityLevel::Custom;
			break;

		default:
			checkNoEntry()
			break;
		}
	}

	/** @brief Constructs the data from a quality level enum value and resolves its display text. */
	explicit FQualityLevelData(const EQualityLevel InLevel)
	{
		switch (InLevel)
		{
		case EQualityLevel::Low:
			LevelTextRepresentation = LimenSettings::QualityLevels::Low;

			break;

		case EQualityLevel::Medium:
			LevelTextRepresentation = LimenSettings::QualityLevels::Medium;

			break;

		case EQualityLevel::High:
			LevelTextRepresentation = LimenSettings::QualityLevels::High;

			break;

		case EQualityLevel::Epic:
			LevelTextRepresentation = LimenSettings::QualityLevels::Epic;

			break;

		case EQualityLevel::Cinematic:
			LevelTextRepresentation = LimenSettings::QualityLevels::Cinematic;

			break;

		case EQualityLevel::Custom:
			LevelTextRepresentation = LimenSettings::QualityLevels::Custom;
			break;

		default:
			checkNoEntry()
			break;
		}

		Level = InLevel;
	}

	/** @brief Constructs the data from a quality level display string; leaves the level Undefined if unrecognized. */
	explicit FQualityLevelData(const FString& InLevel)
	{
		if (InLevel == LimenSettings::QualityLevels::Low.ToString())
		{
			Level = Low;
		}
		else if (InLevel == LimenSettings::QualityLevels::Medium.ToString())
		{
			Level = Medium;
		}
		else if (InLevel == LimenSettings::QualityLevels::High.ToString())
		{
			Level = High;
		}
		else if (InLevel == LimenSettings::QualityLevels::Epic.ToString())
		{
			Level = Epic;
		}
		else if (InLevel == LimenSettings::QualityLevels::Cinematic.ToString())
		{
			Level = Cinematic;
		}
		else if (InLevel == LimenSettings::QualityLevels::Custom.ToString())
		{
			Level = Custom;
		}

		if (Level != Undefined)
		{
			LevelTextRepresentation = FText::FromString(InLevel);
		}
	}

	/** @brief Returns the wrapped quality level. */
	EQualityLevel GetQualityLevel() const
	{
		return Level;
	}

	/** @brief Returns the quality level as the integer value expected by UGameUserSettings scalability APIs. */
	int32 GetUEQualityLevel() const
	{
		return static_cast<int32>(Level);
	}

	/**
	 * @brief Marked public for UHT only. Not intended for use!
	 */
	FQualityLevelData() = default;

private:
	/** @brief Wrapped quality level enum value. */
	UPROPERTY(meta=(AllowPrivateAccess=true), BlueprintReadOnly)
	TEnumAsByte<EQualityLevel> Level = EQualityLevel::Undefined;
};

/**
 * @brief Blueprint-friendly wrapper around a window mode, pairing the engine enum with its display text.
 */
USTRUCT(BlueprintType)
struct FWindowModeData
{
	GENERATED_BODY()


	/** @brief Display name of the window mode, e.g. "Windowed Fullscreen". */
	UPROPERTY(BlueprintReadOnly)
	FText WindowModeTextRepresentation;

	/** @brief Constructs the data from an engine window mode type and resolves its display text. */
	explicit FWindowModeData(const EWindowMode::Type InWindowModeType)
	{
		WindowModeType = InWindowModeType;
		switch (WindowModeType)
		{
		case EWindowMode::Fullscreen:
			WindowModeTextRepresentation = LimenSettings::WindowModes::Fullscreen;
			break;

		case EWindowMode::WindowedFullscreen:
			WindowModeTextRepresentation = LimenSettings::WindowModes::WindowedFullscreen;
			break;

		case EWindowMode::Windowed:
			WindowModeTextRepresentation = LimenSettings::WindowModes::Windowed;
			break;

		default:
			checkNoEntry();
		}
	}

	/** @brief Constructs the data from a window mode display string; unrecognized strings leave the mode at its default. */
	explicit FWindowModeData(const FString& InWindowModeType)
	{
		if (InWindowModeType == LimenSettings::WindowModes::Fullscreen.ToString())
		{
			WindowModeType = EWindowMode::Type::Fullscreen;
			WindowModeTextRepresentation = FText::FromString(InWindowModeType);
		}
		else if (InWindowModeType == LimenSettings::WindowModes::Windowed.ToString())
		{
			WindowModeType = EWindowMode::Type::Windowed;
			WindowModeTextRepresentation = FText::FromString(InWindowModeType);
		}
		else if (InWindowModeType == LimenSettings::WindowModes::WindowedFullscreen.ToString())
		{
			WindowModeType = EWindowMode::Type::WindowedFullscreen;
			WindowModeTextRepresentation = FText::FromString(InWindowModeType);
		}
	}
	
	/** @brief Returns the wrapped engine window mode type. */
	EWindowMode::Type GetWindowMode() const
	{
		return WindowModeType;
	}

	/**
	 * @brief Marked public for UHT only. Not intended for use!
	 */
	FWindowModeData() = default;

private:
	/** @brief Wrapped engine window mode enum value. */
	UPROPERTY(meta=(AllowPrivateAccess=true), BlueprintReadOnly)
	TEnumAsByte<EWindowMode::Type> WindowModeType = static_cast<EWindowMode::Type>(0);
};

/**
 * @brief Static library with helper functions related to graphical options.
 * Wraps UGameUserSettings scalability, resolution, window mode, and ray tracing queries for Blueprint use.
 */
UCLASS()
class LIMENCORE_API ULimenGraphicSettingsLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** @brief Prebuilt data for the fullscreen window mode. */
	inline static const FWindowModeData FullscreenModeData = FWindowModeData(EWindowMode::Fullscreen);
	/** @brief Prebuilt data for the windowed window mode. */
	inline static const FWindowModeData WindowedModeData = FWindowModeData(EWindowMode::Windowed);
	/** @brief Prebuilt data for the windowed fullscreen (borderless) window mode. */
	inline static const FWindowModeData WindowedFullscreenModeData = FWindowModeData(EWindowMode::WindowedFullscreen);

public:
	/** @brief Returns all fullscreen resolutions supported by the current display adapter. */
	UFUNCTION(BlueprintCallable, Category="Limen|Graphic Settings Library")
	static TArray<FResolutionData> GetSupportedResolutions();

	/** @brief Returns the last confirmed screen resolution from the game user settings. */
	UFUNCTION(BlueprintCallable, Category="Limen|Graphic Settings Library")
	static FResolutionData GetCurrentResolution();

	/** @brief Returns the default screen resolution from the game user settings. */
	UFUNCTION(BlueprintCallable, Category="Limen|Graphic Settings Library")
	static FResolutionData GetDefaultResolution();

	/**
	 * @brief Applies a new screen resolution parsed from a "WxH" string.
	 * @param InResolution Resolution string, e.g. "1920x1080".
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Graphic Settings Library")
	static void SetResolution(const FString& InResolution);

	/** @brief Returns data for all supported window modes (fullscreen, windowed fullscreen, windowed). */
	UFUNCTION(BlueprintCallable, Category="Limen|Graphic Settings Library")
	static TArray<FWindowModeData> GetAllWindowModes();

	/** @brief Returns the prebuilt fullscreen window mode data. */
	UFUNCTION(BlueprintCallable, Category="Limen|Graphic Settings Library")
	static const FWindowModeData& GetFullscreenModeData();

	/** @brief Returns the prebuilt windowed window mode data. */
	UFUNCTION(BlueprintCallable, Category="Limen|Graphic Settings Library")
	static const FWindowModeData& GetWindowedModeData();

	/** @brief Returns the prebuilt windowed fullscreen window mode data. */
	UFUNCTION(BlueprintCallable, Category="Limen|Graphic Settings Library")
	static const FWindowModeData& GetWindowedFullscreenModeData();

	/** @brief Returns the current window mode from the game user settings. */
	UFUNCTION(BlueprintCallable, Category="Limen|Graphic Settings Library")
	static FWindowModeData GetCurrentWindowMode();

	/**
	 * @brief Applies a new window mode parsed from its display string.
	 * @param InWindowMode Window mode display name, e.g. "Windowed Fullscreen".
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Graphic Settings Library")
	static void SetWindowMode(const FString& InWindowMode);

	/** @brief Returns data for all quality levels (Low through Cinematic, plus Custom). */
	UFUNCTION(BlueprintCallable, Category="Limen|Graphic Settings Library")
	static TArray<FQualityLevelData> GetAllQualityLevels();

	/** @brief Returns the current overall scalability level from the game user settings. */
	UFUNCTION(BlueprintCallable, Category="Limen|Graphic Settings Library")
	static FQualityLevelData GetOverallQualityLevel();

	/**
	 * @brief Applies a new overall scalability level parsed from its display string.
	 * @param InQualityLevel Quality level display name, e.g. "Epic".
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Graphic Settings Library")
	static void SetOverallQualityLevel(const FString& InQualityLevel);

	/**
	 * @brief Reads the current resolution scale (screen percentage) information.
	 * @param CurrentScaleNormalized Current scale normalized to 0-1.
	 * @param CurrentScaleValue Current scale as a percentage value.
	 * @param MinScaleValue Minimum allowed scale value.
	 * @param MaxScaleValue Maximum allowed scale value.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Graphic Settings Library")
	static void GetResolutionScale(float& CurrentScaleNormalized, float& CurrentScaleValue, float& MinScaleValue,
	                               float& MaxScaleValue);

	/**
	 * @brief Sets the resolution scale (screen percentage).
	 * @param InResolutionQuality New resolution scale value.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Graphic Settings Library")
	static void SetResolutionScale(const float InResolutionQuality);

	/** @brief Returns the current view distance quality level. */
	UFUNCTION(BlueprintCallable, Category="Limen|Graphic Settings Library")
	static FQualityLevelData GetViewDistanceQuality();

	/**
	 * @brief Sets the view distance quality level.
	 * @param InViewDistanceQuality Quality level to apply.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Graphic Settings Library")
	static void SetViewDistanceQuality(const FQualityLevelData& InViewDistanceQuality);

	/** @brief Returns the current anti-aliasing quality level. */
	UFUNCTION(BlueprintCallable, Category="Limen|Graphic Settings Library")
	static FQualityLevelData GetAntiAliasingQuality();

	/**
	 * @brief Sets the anti-aliasing quality level.
	 * @param InAntiAliasingQuality Quality level to apply.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Graphic Settings Library")
	static void SetAntiAliasingQuality(const FQualityLevelData& InAntiAliasingQuality);

	/** @brief Returns the current shadow quality level. */
	UFUNCTION(BlueprintCallable, Category="Limen|Graphic Settings Library")
	static FQualityLevelData GetShadowQuality();

	/**
	 * @brief Sets the shadow quality level.
	 * @param InQuality Quality level to apply.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Graphic Settings Library")
	static void SetShadowQuality(const FQualityLevelData& InQuality);

	/** @brief Returns the current global illumination quality level. */
	UFUNCTION(BlueprintCallable, Category="Limen|Graphic Settings Library")
	FQualityLevelData GetGlobalIlluminationQuality();

	/**
	 * @brief Sets the global illumination quality level.
	 * @param InQuality Quality level to apply.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Graphic Settings Library")
	static void SetGlobalIlluminationQuality(const FQualityLevelData& InQuality);

	/** @brief Returns the current reflection quality level. */
	UFUNCTION(BlueprintCallable, Category="Limen|Graphic Settings Library")
	static FQualityLevelData GetReflectionQuality();

	/**
	 * @brief Sets the reflection quality level.
	 * @param InQuality Quality level to apply.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Graphic Settings Library")
	static void SetReflectionQuality(const FQualityLevelData& InQuality);

	/** @brief Returns the current post process quality level. */
	UFUNCTION(BlueprintCallable, Category="Limen|Graphic Settings Library")
	static FQualityLevelData GetPostProcessQuality();

	/**
	 * @brief Sets the post process quality level.
	 * @param InQuality Quality level to apply.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Graphic Settings Library")
	static void SetPostProcessQuality(const FQualityLevelData& InQuality);

	/** @brief Returns the current texture quality level. */
	UFUNCTION(BlueprintCallable, Category="Limen|Graphic Settings Library")
	static FQualityLevelData GetTextureQuality();

	/**
	 * @brief Sets the texture quality level.
	 * @param InQuality Quality level to apply.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Graphic Settings Library")
	static void SetTextureQuality(const FQualityLevelData& InQuality);

	/** @brief Returns the current visual effects quality level. */
	UFUNCTION(BlueprintCallable, Category="Limen|Graphic Settings Library")
	static FQualityLevelData GetVisualEffectsQuality();

	/**
	 * @brief Sets the visual effects quality level.
	 * @param InQuality Quality level to apply.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Graphic Settings Library")
	static void SetVisualEffectsQuality(const FQualityLevelData& InQuality);

	/** @brief Returns the current foliage quality level. */
	UFUNCTION(BlueprintCallable, Category="Limen|Graphic Settings Library")
	static FQualityLevelData GetFoliageQuality();

	/**
	 * @brief Sets the foliage quality level.
	 * @param InQuality Quality level to apply.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Graphic Settings Library")
	static void SetFoliageQuality(const FQualityLevelData& InQuality);

	/** @brief Returns the current shading quality level. */
	UFUNCTION(BlueprintCallable, Category="Limen|Graphic Settings Library")
	static FQualityLevelData GetShadingQuality();

	/**
	 * @brief Sets the shading quality level.
	 * @param InQuality Quality level to apply.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Graphic Settings Library")
	static void SetShadingQuality(const FQualityLevelData& InQuality);

	/** @brief Applies all pending general and resolution settings from the game user settings. */
	UFUNCTION(BlueprintCallable, Category="Limen|Graphic Settings Library")
	static void ApplyAllSettings();

	/** @brief Saves all current game user settings to disk. */
	UFUNCTION(BlueprintCallable, Category="Limen|Graphic Settings Library")
	static void SaveAllSettings();

	/**
	 * @brief Enables or disables ray tracing via the r.RayTracing console variable.
	 * @param bEnable Whether ray tracing should be enabled.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Graphic Settings Library")
	static void EnableRayTracing(const bool bEnable);

	/** @brief Returns whether ray tracing is currently enabled (r.RayTracing). */
	UFUNCTION(BlueprintCallable, Category="Limen|Graphic Settings Library", BlueprintPure)
	static bool IsRayTracingEnabled();

	/** @brief Returns whether the current RHI hardware supports ray tracing. */
	UFUNCTION(BlueprintCallable, Category="Limen|Graphic Settings Library", BlueprintPure)
	static bool IsRaytracingSupported();
};
