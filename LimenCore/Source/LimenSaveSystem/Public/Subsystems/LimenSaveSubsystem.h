// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Widgets/LimenSaveWidget.h"
#include "LimenSaveSubsystem.generated.h"


class USaveGame;
class ULimenSaveData;

/** @brief State of the save subsystem's current save or load operation. */
UENUM(BlueprintType)
enum class ESaveState : uint8
{
	/** @brief No save or load operation has been reported yet. */
	Undefined,
	/** @brief A save operation is in progress. */
	Saving,
	/** @brief The most recent save operation completed successfully. */
	SavingComplete,
	/** @brief A load operation is in progress. */
	Loading,
	/** @brief The most recent load operation completed successfully. */
	LoadingComplete,
	/** @brief The most recent save operation failed. */
	SavingFailed,
	/** @brief The most recent load operation failed. */
	LoadingFailed,
};

UCLASS()
class LIMENSAVESYSTEM_API ULimenSaveSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

	/** @brief Delegate broadcast whenever the asynchronous save/load state changes. */
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAsyncSaveStateChanged, const ESaveState, CurrentSaveState);
	
public:	
	/** @brief Reports asynchronous save/load state changes to listeners. */
	UPROPERTY(BlueprintAssignable)
	FAsyncSaveStateChanged OnSaveStateChanged;

	/** @brief Creates the save subsystem and initializes its default state. */
	ULimenSaveSubsystem();
	/** @brief Initializes the subsystem for the owning game instance. */
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	/** @brief Releases subsystem resources and prevents further async callbacks. */
	virtual void Deinitialize() override;

	/** @brief Gets the save subsystem associated with a world. @return Null if the world is null or has no game instance. */
	static ULimenSaveSubsystem* Get(const UWorld* World);

	/** @brief Saves data synchronously under the specified slot name. */
	UFUNCTION(BlueprintCallable, Category="Limen|Save System")
	bool SaveData(ULimenSaveData* SaveData, const FString& DataName);
	/** @brief Creates and saves an instance of the requested save-data type. */
	template<typename T>
	bool SaveData(const FString& DataName)
	{
		static_assert(TIsDerivedFrom<T, ULimenSaveData>::IsDerived);
		return SaveData(NewObject<T>(), DataName);
	}
	/** @brief Saves data asynchronously and invokes the callback when complete. */
	bool SaveDataAsync(ULimenSaveData* SaveData, const FString& DataName, const TFunction<void(const FString&, const int32, const bool)>& SaveFinishCallback);
	/** @brief Creates and asynchronously saves an instance of the requested type. */
	template<typename T>
	bool SaveDataAsync(const FString& DataName, const TFunction<void(const FString&, const int32, const bool)>& SaveFinishCallback)
	{
		static_assert(TIsDerivedFrom<T, ULimenSaveData>::IsDerived);
		return SaveDataAsync(NewObject<T>(), DataName, SaveFinishCallback);
	}
	
	/** @brief Loads save data synchronously from the specified slot name. */
	UFUNCTION(BlueprintCallable, Category="Limen|Save System")
	ULimenSaveData* LoadData(const FString& DataName);
	/** @brief Loads data and casts it to the requested save-data type. */
	template<typename SaveDataClass>
	SaveDataClass* LoadData(const FString& DataName)
	{
		static_assert(std::is_base_of_v<ULimenSaveData, SaveDataClass>);
		return Cast<SaveDataClass>(LoadData(DataName));
	}
	/** @brief Loads save data asynchronously and invokes the callback when complete. */
	bool LoadDataAsync(const FName& DataName, const TFunction<void(const FString&, const int32, ULimenSaveData*)>& LoadFinishCallback);

	/** @brief Returns whether an asynchronous save or load operation is in progress. */
	bool IsAsyncOperationInProgress() const;
	
protected:
	/** @brief Updates state and presentation when an asynchronous save starts. */
	void AsyncSaveStarted(const FString& StringDataName, const int32 UserIndex);
	/** @brief Handles completion of an asynchronous save operation. */
	void AsyncSaveFinished(const FString& StringDataName, const int32 UserIndex, const bool bSuccess);

private:
	/** @brief Whether an asynchronous save or load operation is currently active. */
	bool bIsAsyncOperationInProgress;
	/** @brief Whether the subsystem has completed deinitialization. */
	bool bIsDeinitialized = false;

	/** @brief Whether to show the save widget during asynchronous operations. */
	bool bShouldShowSaveWidget;
	/** @brief Strong reference keeping the save widget alive while it is displayed. */
	TStrongObjectPtr<ULimenSaveWidget> SaveWidgetStrongPtr;

	/** @brief Handles the save widget animation finishing its visibility transition. */
	UFUNCTION()
	void SaveWidgetAnimationFinished(const bool bIsVisible);
};

/** @brief Helpers for compact serialization of primitive values. */
class FLimenSerialization
{
public:
	/** @brief Converts a boolean value to its compact numeric name representation. */
	FORCEINLINE static FName BoolToName(const bool bValue)
	{
		return bValue ? TEXT("1") : TEXT("0");
	}
	/** @brief Converts the compact numeric name representation back to a boolean. */
	FORCEINLINE static bool NameToBool(const FName& Value)
	{
		return Value.ToString().ToBool();
	}
};
