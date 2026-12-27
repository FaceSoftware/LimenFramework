// Copyright Face Software. All Rights Reserved.


#include "Subsystems/LimenSaveSubsystem.h"

#include "Blueprint/UserWidget.h"
#include "DeveloperSettings/LimenSaveSystemDeveloperSettings.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "SaveGames/LimenSaveData.h"
#include "Widgets/LimenSaveWidget.h"


DEFINE_LOG_CATEGORY_STATIC(LogLimenSaveSubsystem, Log, All);

ULimenSaveSubsystem::ULimenSaveSubsystem()
{
	bShouldShowSaveWidget = false;
}

void ULimenSaveSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	bIsDeinitialized = false;

	auto* Settings = GetDefault<ULimenSaveSystemDeveloperSettings>();
	if (Settings->SaveWidgetClass)
	{
		auto* SaveWidget = CreateWidget<ULimenSaveWidget>(GetWorld(),
														  Settings->SaveWidgetClass.Get(),
														  TEXT("SaveWidget"));

		if (SaveWidget)
		{
			SaveWidgetStrongPtr = TStrongObjectPtr(SaveWidget);
			SaveWidgetStrongPtr->OnLimenAnimationFinished.AddUObject(this, &ThisClass::SaveWidgetAnimationFinished);
		}
		else
		{
			UE_LOG(LogLimenSaveSubsystem, Warning, TEXT("Failed to create save widget of class '%s'."),
				   *GetNameSafe(Settings->SaveWidgetClass.Get()));
		}
	}
}

void ULimenSaveSubsystem::Deinitialize()
{
	bIsDeinitialized = true;
	bIsAsyncOperationInProgress = false;
	bShouldShowSaveWidget = false;
	Super::Deinitialize();

	if (SaveWidgetStrongPtr.IsValid())
	{
		SaveWidgetStrongPtr->OnLimenAnimationFinished.RemoveAll(this);
		SaveWidgetStrongPtr->HideAndRemoveFromParent();
		SaveWidgetStrongPtr.Reset();
	}
}

ULimenSaveSubsystem* ULimenSaveSubsystem::Get(const UWorld* World)
{
	if (!World)
	{
		return nullptr;
	}

	const auto* GameInstance = World->GetGameInstance();
	return GameInstance ? GameInstance->GetSubsystem<ULimenSaveSubsystem>() : nullptr;
}

bool ULimenSaveSubsystem::SaveData(ULimenSaveData* SaveData, const FString& DataName)
{
	if (SaveData == nullptr || DataName.IsEmpty())
	{
		return false;
	}

	return UGameplayStatics::SaveGameToSlot(SaveData, DataName, 0);
}

bool ULimenSaveSubsystem::SaveDataAsync(ULimenSaveData* SaveData, const FString& DataName, const TFunction<void(const FString&, const int32, const bool)>& SaveFinishCallback)
{
	if (SaveData == nullptr || DataName.IsEmpty() || bIsAsyncOperationInProgress || bIsDeinitialized)
	{
		return false;
	}

	// Do not pass the "SaveFinishCallback" by reference, pass it by copy,
	// or the variable will go out of scope causing the reference to be lost...
	FAsyncSaveGameToSlotDelegate SaveDelegate;
	SaveDelegate.BindWeakLambda(this, [this, SaveFinishCallback] (const FString& StringDataName, const int32 UserIndex, const bool bSuccess)
	{
		if (bIsDeinitialized) { return; }
		AsyncSaveFinished(StringDataName, UserIndex, bSuccess);
		if (!bIsDeinitialized && SaveFinishCallback)
		{
			SaveFinishCallback(StringDataName, UserIndex, bSuccess);
		}
	});

	AsyncSaveStarted(DataName, 0);
	UGameplayStatics::AsyncSaveGameToSlot(SaveData, DataName, 0, SaveDelegate);
	return true;
}

ULimenSaveData* ULimenSaveSubsystem::LoadData(const FString& DataName)
{
	if (!UGameplayStatics::DoesSaveGameExist(DataName, 0))
	{
		return nullptr;
	}

	USaveGame* LoadedData = UGameplayStatics::LoadGameFromSlot(DataName, 0);	
	return Cast<ULimenSaveData>(LoadedData);
}

bool ULimenSaveSubsystem::LoadDataAsync(const FName& DataName, const TFunction<void(const FString&, const int32, ULimenSaveData*)>& LoadFinishCallback)
{
	if (DataName.IsNone() || bIsAsyncOperationInProgress || bIsDeinitialized)
	{
		return false;
	}

	// Do not pass the "LoadFinishCallback" by reference, pass it by copy, or the variable will go out of scope and reference nothing...
	FAsyncLoadGameFromSlotDelegate LoadDelegate;
	LoadDelegate.BindWeakLambda(this, [this, LoadFinishCallback] (const FString& StringDataName, const int32 UserIndex, USaveGame* LoadedData)
	{
		if (bIsDeinitialized) { return; }
		TStrongObjectPtr<ULimenSaveData> Data(Cast<ULimenSaveData>(LoadedData));
		bIsAsyncOperationInProgress = false;
		OnSaveStateChanged.Broadcast(Data.IsValid() ? ESaveState::LoadingComplete : ESaveState::LoadingFailed);
		if (!bIsDeinitialized && LoadFinishCallback)
		{
			LoadFinishCallback(StringDataName, UserIndex, Data.Get());
		}
	});

	bIsAsyncOperationInProgress = true;
	OnSaveStateChanged.Broadcast(ESaveState::Loading);
	UGameplayStatics::AsyncLoadGameFromSlot(DataName.ToString(), 0, LoadDelegate);
	return true;
}

bool ULimenSaveSubsystem::IsAsyncOperationInProgress() const
{
	return bIsAsyncOperationInProgress;
}

void ULimenSaveSubsystem::AsyncSaveStarted(const FString& StringDataName, const int32 UserIndex)
{
	bIsAsyncOperationInProgress = true;

	if (SaveWidgetStrongPtr.IsValid())
	{
		SaveWidgetStrongPtr->ShowWidget();
		SaveWidgetStrongPtr->SaveStarted();
		bShouldShowSaveWidget = true;
	}

	OnSaveStateChanged.Broadcast(ESaveState::Saving);
}

void ULimenSaveSubsystem::AsyncSaveFinished(const FString& StringDataName, const int32 UserIndex, const bool bSuccess)
{
	bIsAsyncOperationInProgress = false;

	if (SaveWidgetStrongPtr.IsValid())
	{
		SaveWidgetStrongPtr->SaveFinished();
		SaveWidgetStrongPtr->HideWidget();
		bShouldShowSaveWidget = false;
	}

	OnSaveStateChanged.Broadcast(bSuccess ? ESaveState::SavingComplete : ESaveState::SavingFailed);
}

void ULimenSaveSubsystem::SaveWidgetAnimationFinished(const bool bIsVisible)
{
	if (bIsVisible && !bShouldShowSaveWidget)
	{
		SaveWidgetStrongPtr->HideWidget();
	}
	else if (!bIsVisible && bShouldShowSaveWidget)
	{
		SaveWidgetStrongPtr->ShowWidget();
	}
}
