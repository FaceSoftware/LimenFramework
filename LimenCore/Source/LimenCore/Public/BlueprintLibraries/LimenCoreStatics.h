// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "LimenCoreStatics.generated.h"


namespace EDynamicGlobalIlluminationMethod
{
	enum Type : int;
}

namespace EReflectionMethod
{
	enum Type : int;
}

class ULimenGlobalRandomStreamSubsystem;
class APostProcessVolume;

/**
 * @brief Simple pair of two floats, exposed to Blueprint for convenience.
 */
USTRUCT(BlueprintType)
struct FPair
{
	GENERATED_BODY()

	/** @brief First value of the pair. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float A;
	/** @brief Second value of the pair. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float B;

	/** @brief Default constructor; initializes both values to zero. */
	FPair() : A(0.f), B(0.f) {}
};

/**
 * @brief Verbosity levels for Limen log messages.
 */
UENUM(BlueprintType)
enum class ELogType : uint8
{
	/** @brief Standard informational message. */
	Log,
	/** @brief Warning message. */
	Warning,
	/** @brief Error message. */
	Error,
	/** @brief No logging; hidden from Blueprint pickers. */
	None UMETA(Hidden),
};

/**
 * @brief Simplified world type classification used by Blueprint callers.
 */
UENUM(BlueprintType)
enum class EMinimalWorldTypes : uint8
{
	/** @brief An untyped world, in most cases this will be the vestigial worlds of streamed in sub-levels */
	Untyped,

	/** @brief The game world */
	Game,

	/** @brief A world being edited in the editor */
	Editor,

	/** @brief A Play In Editor world */
	PIE,

	/** @brief A preview world for an editor tool */
	EditorPreview,

	/** @brief A preview world for a game */
	GamePreview,

	/** @brief A minimal RPC world for a game */
	GameRPC,

	/** @brief An editor world that was loaded but not currently being edited in the level editor */
	Inactive
};


/**
 * @brief General-purpose Blueprint function library with logging, time, navigation, string, and config helpers.
 */
UCLASS()
class LIMENCORE_API ULimenCoreStatics : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * @brief Logs a message through the Limen log category and optionally prints it to screen (non-shipping builds).
	 * @param Caller Object used to resolve the world and prefix the on-screen message.
	 * @param LogText Message to log.
	 * @param Verbosity Log, warning, or error level.
	 * @param bPrintToScreen Whether to also display the message on screen.
	 * @param Key Screen message key used to replace previous messages with the same key.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Debug", meta=(WorldContext=Caller, Development))
	static void LimenLog(const UObject* Caller, const FString LogText, const ELogType Verbosity = ELogType::Log, const bool bPrintToScreen = true, FName Key = NAME_None);

	/**
	 * @brief Logs a message without a UObject caller, using an explicit function name as the source label.
	 * @param FunctionName Name shown as the message source on screen and in logs.
	 * @param LogText Message to log.
	 * @param Verbosity Log, warning, or error level.
	 * @param bPrintToScreen Whether to also display the message on screen.
	 * @param Key Screen message key used to replace previous messages with the same key.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Debug", meta=(WorldContext=Caller))
	static void StaticLimenLog(const FString FunctionName, const FString LogText, const ELogType Verbosity = ELogType::Log, const bool bPrintToScreen = true, FName Key = NAME_None);

	/**
	 * @brief Outputs whether the game is running inside the editor (PIE).
	 * @param bIsEditorGame True when compiled with editor support (i.e. running in editor), false otherwise.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Debug", meta=(ExpandBoolAsExecs="bIsEditorGame"))
	static void IsGamePlayingInEditor(bool& bIsEditorGame);

	/**
	 * @brief Sets the dynamic global illumination method on a post process volume's settings.
	 * @param PostProcessVolume Volume whose GI method should be changed.
	 * @param NewMethod New dynamic global illumination method.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Post Process")
	static void SetDynamicGlobalIlluminationMethod(APostProcessVolume* PostProcessVolume, EDynamicGlobalIlluminationMethod::Type NewMethod);

	/**
	 * @brief Sets the reflection method on a post process volume's settings.
	 * @param PostProcessVolume Volume whose reflection method should be changed.
	 * @param NewMethod New reflection method.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Post Process")
	static void SetReflectionMethod(APostProcessVolume* PostProcessVolume, EReflectionMethod::Type NewMethod);

	/** @brief Returns the current local time formatted as "HH:MM:SS". */
	UFUNCTION(BlueprintCallable, Category="Limen|Time")
	static FText GetCurrentTime();

	/** @brief Returns the current date formatted as "Month Dth, YYYY" (e.g. "December 7th, 2026"). */
	UFUNCTION(BlueprintCallable, Category="Limen|Time")
	static FText GetCurrentDate();

	/**
	 * @brief Finds the first actor in the world whose name matches ActorName.
	 * @param Caller Object used to resolve the world to search.
	 * @param ActorName Name of the actor to find.
	 * @return The matching actor, or nullptr if none was found.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Time", meta=(WorldContext=Caller))
	static AActor* GetActorWithName(const UObject* Caller, const FString& ActorName);

	/**
	 * @brief Finds the first actor in the world carrying the given tag.
	 * @param Caller Object used to resolve the world to search.
	 * @param Tag Tag to look for on actors.
	 * @return The matching actor, or nullptr if none was found.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Time", meta=(WorldContext=Caller))
	static AActor* GetActorWithTag(const UObject* Caller, const FName& Tag);

	/**
	 * @brief Returns a simplified classification of the caller's world type.
	 * @param Caller Object used to resolve the world to classify.
	 * @return The world type corresponding to the caller's world.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Debug", meta=(WorldContext=Caller, ExpandEnumAsExecs="ReturnValue"))
	static EMinimalWorldTypes GetWorldType(const UObject* Caller);

	/**
	 * @brief Checks whether a full navigation path exists between two locations.
	 * @param WorldContext Object used to resolve the world and its navigation system.
	 * @param Start Path start location.
	 * @param End Path end location.
	 * @return True if a complete (non-partial) navigation path was found, false otherwise.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Navigation", meta=(WorldContext=WorldContext), BlueprintPure)
	static bool AreLocationsReachableByNavigation(const UObject* WorldContext, const FVector& Start, const FVector& End);

	/** @brief Returns the project's default game map name from GameMapsSettings. */
	UFUNCTION(BlueprintCallable, Category="Limen|Navigation", BlueprintPure)
	static FString GetGameDefaultMap();

	/** @brief Returns the project's transition map asset name from GameMapsSettings. */
	UFUNCTION(BlueprintCallable, Category="Limen|Navigation", BlueprintPure)
	static FString GetGameTransitionMap();

	/**
	 * @brief Replaces the character at Index in String with the first character of Char.
	 * @param String Source string.
	 * @param Index Position of the character to replace.
	 * @param Char Replacement string; only its first character is used.
	 * @param OutString Resulting string with the replaced character.
	 * @return True if the replacement was applied, false if the index or Char was invalid.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|String", meta=(ExpandEnumAsExecs="ReturnValue"))
	static bool SetCharacterAtIndex(const FString& String, const int32 Index, const FString& Char, FString& OutString);

	/** @brief Returns the project title from GeneralProjectSettings (Game.ini). */
	UFUNCTION(BlueprintCallable, Category = "Game Config", BlueprintPure)
	static FString GetProjectTitle();

	/** @brief Returns the project version from GeneralProjectSettings (Game.ini). */
	UFUNCTION(BlueprintCallable, Category = "Game Config", BlueprintPure)
	static FString GetProjectVersion();

	/** @brief Returns the copyright notice from GeneralProjectSettings (Game.ini). */
	UFUNCTION(BlueprintCallable, Category = "Game Config", BlueprintPure)
	static FString GetCopyrightNotice();

	/**
	 * @brief Reads inbound and outbound packet loss percentages from a player controller's net connection.
	 * @param PC Controller whose connection statistics are read.
	 * @param InLoss Percentage of packets lost on the inbound path.
	 * @param OutLoss Percentage of packets lost on the outbound path.
	 */
	UFUNCTION(BlueprintCallable, Category = "Network")
	static void GetPacketLoss(APlayerController* PC, float& InLoss, float& OutLoss);
};

/**
 * @brief Free-function wrapper around ULimenCoreStatics::LimenLog for use from C++.
 * @param Caller Object used to resolve the world and prefix the on-screen message.
 * @param LogText Message to log.
 * @param Verbosity Log, warning, or error level.
 * @param bPrintToScreen Whether to also display the message on screen.
 * @param Key Screen message key used to replace previous messages with the same key.
 */
static void LimenLog(const UObject* Caller, const FString& LogText, const ELogType Verbosity = ELogType::Log,
					 const bool bPrintToScreen = true, const FName& Key = NAME_None)
{
	ULimenCoreStatics::LimenLog(Caller, LogText, Verbosity, bPrintToScreen, Key);
}
/**
 * @brief Free-function wrapper around ULimenCoreStatics::StaticLimenLog for use from C++.
 * @param CallerString Name shown as the message source.
 * @param LogText Message to log.
 * @param Verbosity Log, warning, or error level.
 * @param bPrintToScreen Whether to also display the message on screen.
 * @param Key Screen message key used to replace previous messages with the same key.
 */
static void LimenLog(const FString& CallerString, const FString& LogText, const ELogType Verbosity = ELogType::Log,
					 const bool bPrintToScreen = true, const FName& Key = NAME_None)
{
	ULimenCoreStatics::StaticLimenLog(CallerString, LogText, Verbosity, bPrintToScreen, Key);
}


/**
 * @brief Comparison operators for Blueprint-driven value checks.
 */
UENUM(BlueprintType)
enum class ELimenComparisonOperator : uint8
{
	/** @brief True when the left value is greater than the right value. */
	GreaterThan,
	/** @brief True when the left value is less than the right value. */
	LessThan,
	/** @brief True when both values are equal. */
	Equal,
	/** @brief True when both values differ. */
	NotEqual,
	/** @brief True when the left value is greater than or equal to the right value. */
	GreaterThanOrEqualTo,
	/** @brief True when the left value is less than or equal to the right value. */
	LessThanOrEqualTo,
};
