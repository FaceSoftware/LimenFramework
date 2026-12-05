// Copyright Face Software. All Rights Reserved.


#include "Subsystems/LimenModalsSubsystem.h"

#include "Blueprint/UserWidget.h"
#include "Developer/LimenModalsDeveloperSettings.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"


bool ULimenModalsSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	if (!Super::ShouldCreateSubsystem(Outer))
	{
		return false;
	}

	return !IsRunningDedicatedServer();
}

ULimenGenericModalWidget* ULimenModalsSubsystem::DisplayConfirmationModal(const FModalParams& InParams)
{
	const ULimenModalsDeveloperSettings* Settings = GetDefault<ULimenModalsDeveloperSettings>();
	check(Settings != nullptr);
	
	ULimenGenericModalWidget* ModalWidget = DisplayModalInternal(Settings->ConfirmationModalClass.LoadSynchronous(), InParams);
	return ModalWidget;
}

ULimenGenericModalWidget* ULimenModalsSubsystem::DisplayConsentModal(const FModalParams& InParams)
{
	const ULimenModalsDeveloperSettings* Settings = GetDefault<ULimenModalsDeveloperSettings>();
	check(Settings != nullptr);
	
	ULimenGenericModalWidget* ModalWidget = DisplayModalInternal(Settings->ConsentModalClass.LoadSynchronous(), InParams);
	return ModalWidget;
}

ULimenGenericModalWidget* ULimenModalsSubsystem::DisplayTimedModal(const FModalParams& InParams)
{
	const ULimenModalsDeveloperSettings* Settings = GetDefault<ULimenModalsDeveloperSettings>();
	check(Settings != nullptr);
	
	ULimenGenericModalWidget* ModalWidget = DisplayModalInternal(Settings->TimedModalClass.LoadSynchronous(), InParams);
	return ModalWidget;
}

ULimenGenericModalWidget* ULimenModalsSubsystem::DisplayModalInternal(const TSubclassOf<ULimenGenericModalWidget>& ModalClass, const FModalParams& InParams) const
{
	UWorld* World = GetWorld();
	if (!ModalClass || ModalClass->HasAnyClassFlags(CLASS_Abstract) || !IsValid(World) || !World->GetGameInstance())
	{
		return nullptr;
	}
	ULimenGenericModalWidget* ModalWidgetInstance = CreateWidget<ULimenGenericModalWidget>(World, ModalClass);
	if (!IsValid(ModalWidgetInstance)) return nullptr;

	ModalWidgetInstance->SetParams(InParams);
	ModalWidgetInstance->ShowWidget();

	return ModalWidgetInstance;
}

UConfirmationModalAsyncAction* UConfirmationModalAsyncAction::DisplayConfirmationModal(
	const UObject* WorldContextObject, const FModalParams& InParams)
{
	UConfirmationModalAsyncAction* Instance = NewObject<UConfirmationModalAsyncAction>();
	Instance->World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	Instance->Params = InParams;
	if (Instance->World && Instance->World->GetGameInstance()) Instance->RegisterWithGameInstance(WorldContextObject);
	return Instance;
}

void UConfirmationModalAsyncAction::Activate()
{
	if (bActivated || bFinished) return;
	bActivated = true;
	Super::Activate();

	UGameInstance* GameInstance = IsValid(World) ? World->GetGameInstance() : nullptr;
	ULimenModalsSubsystem* ModalSubsystem = GameInstance ? GameInstance->GetSubsystem<ULimenModalsSubsystem>() : nullptr;
	ULimenGenericModalWidget* ModalWidget = ModalSubsystem ? ModalSubsystem->DisplayConfirmationModal(Params) : nullptr;
	if (IsValid(ModalWidget))
	{
		ActiveModal = ModalWidget;
		ModalWidget->OnModalResponseReceived.AddUObject(this, &ThisClass::ModalDismissed);
	}
	else
	{
		SetReadyToDestroy();
	}
}

void UConfirmationModalAsyncAction::SetReadyToDestroy()
{
	bFinished = true;
	if (ActiveModal.IsValid()) ActiveModal->OnModalResponseReceived.RemoveAll(this);
	ActiveModal.Reset();
	OnModalDismissed.Clear();
	World = nullptr;
	Super::SetReadyToDestroy();
}

void UConfirmationModalAsyncAction::ModalDismissed(ULimenGenericModalWidget* ModalWidget, const bool bAccepted)
{
	if (bFinished) return;
	FConfirmationModalDelegate Callback = OnModalDismissed;
	SetReadyToDestroy();
	Callback.Broadcast(ModalWidget);
}

UConsentModalAsyncAction* UConsentModalAsyncAction::DisplayConsentModal(const UObject* WorldContextObject,
	const FModalParams& InParams)
{
	UConsentModalAsyncAction* Instance = NewObject<UConsentModalAsyncAction>();
	Instance->World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	Instance->Params = InParams;
	if (Instance->World && Instance->World->GetGameInstance()) Instance->RegisterWithGameInstance(WorldContextObject);
	return Instance;
}

void UConsentModalAsyncAction::Activate()
{
	if (bActivated || bFinished) return;
	bActivated = true;
	Super::Activate();

	UGameInstance* GameInstance = IsValid(World) ? World->GetGameInstance() : nullptr;
	ULimenModalsSubsystem* ModalSubsystem = GameInstance ? GameInstance->GetSubsystem<ULimenModalsSubsystem>() : nullptr;
	ULimenGenericModalWidget* ModalWidget = ModalSubsystem ? ModalSubsystem->DisplayConsentModal(Params) : nullptr;
	if (IsValid(ModalWidget))
	{
		ActiveModal = ModalWidget;
		ModalWidget->OnModalResponseReceived.AddUObject(this, &ThisClass::ModalDismissed);
	}
	else
	{
		SetReadyToDestroy();
	}
}

void UConsentModalAsyncAction::SetReadyToDestroy()
{
	bFinished = true;
	if (ActiveModal.IsValid()) ActiveModal->OnModalResponseReceived.RemoveAll(this);
	ActiveModal.Reset();
	OnModalDismissed.Clear();
	World = nullptr;
	Super::SetReadyToDestroy();
}

void UConsentModalAsyncAction::ModalDismissed(ULimenGenericModalWidget* ModalWidget, const bool bAccepted)
{
	if (bFinished) return;
	FConsentModalDelegate Callback = OnModalDismissed;
	SetReadyToDestroy();
	Callback.Broadcast(ModalWidget, bAccepted);
}
