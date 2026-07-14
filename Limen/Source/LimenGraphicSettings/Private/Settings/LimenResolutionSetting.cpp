// Copyright Face Software. All Rights Reserved.


#include "Settings/LimenResolutionSetting.h"

#include "DynamicRHI.h"
#include "TimerManager.h"
#include "UnrealEngine.h"
#include "BlueprintLibraries/LimenString.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameUserSettings.h"
#include "Settings/LimenWindowModeSetting.h"
#include "Subsystems/LimenModalsSubsystem.h"
#include "Subsystems/LimenModularSettingsSubsystem.h"


#define LOCTEXT_NAMESPACE "ResolutionSetting"


ULimenResolutionSetting::ULimenResolutionSetting(): bIsResolutionChangeConfirmed(false), bShouldTick(false),
													CurrentTime(0)
{
	DevelopmentName = TEXT("setting_resolution");
	Category = LOCTEXT("Category", "Display");
	DisplayName = LOCTEXT("DisplayName", "Resolution");
	Description = LOCTEXT("Description", "Defines the display resolution, higher is better.");
	
	ResolutionChangeTimeout = 10.f;
	ConfirmationModalTitle = LOCTEXT("ConfirmationModalTitle", "New resolution");
	ConfirmationModalText = LOCTEXT("ConfirmationModalText", "To prevent the UI from becoming unusable, the settings will be reverted in {0} seconds. Click \"Ok\" if the current resolution works for your monitor.");
	
#if WITH_EDITORONLY_DATA
	bApplySettingInEditor = false;
#endif
}

void ULimenResolutionSetting::NotifySubsystemInitialized(ULimenModularSettingsSubsystem* ModularSettingsSubsystem)
{
	Super::NotifySubsystemInitialized(ModularSettingsSubsystem);

	if (ULimenSetting* WindowModeSetting = ModularSettingsSubsystem->GetItem<ULimenSetting>(ULimenWindowModeSetting::StaticClass()))
	{
		WindowModeSetting->OnSettingUpdated.AddUObject(this, &ThisClass::OnWindowModeUpdated);
	}
	
	if (ULimenSetting* MonitorDisplaySetting = ModularSettingsSubsystem->GetItem<ULimenSetting>(ULimenWindowModeSetting::StaticClass()))
	{
		MonitorDisplaySetting->OnSettingUpdated.AddUObject(this, &ThisClass::OnMonitorDisplayUpdated);
	}
}

bool ULimenResolutionSetting::CanEdit() const
{
	return CurrentWindowMode != EWindowMode::WindowedFullscreen;
}

void ULimenResolutionSetting::SetDefaults()
{
	PossibleSelections.Empty();
	
	const FString FormattedSystemResolution = FormatResolution(GSystemResolution.ResX, GSystemResolution.ResY);
	
	FSelectionSettingEntry DefaultEntry;
	DefaultEntry.Id = FName(FormattedSystemResolution);
	DefaultEntry.SettingEntryDisplayText = FText::AsCultureInvariant(FormattedSystemResolution);
	
	if (FScreenResolutionArray SupportedResolutions; GDynamicRHI->RHIGetAvailableResolutions(SupportedResolutions, true))
	{
		for (FScreenResolutionRHI& SupportedResolution : SupportedResolutions)
		{
			const FString FormattedResolution = FormatResolution(SupportedResolution);
			
			FSelectionSettingEntry Entry;
			Entry.Id = FName(FormattedResolution);
			Entry.SettingEntryDisplayText = FText::AsCultureInvariant(FormattedResolution);
			PossibleSelections.Push(Entry);
		}
	}
	else
	{
		PossibleSelections.Push(DefaultEntry);
	}
	
	DefaultSelectionId = DefaultEntry.Id;
	
	OnSettingPossibleValuesUpdated.Broadcast(this);
}

void ULimenResolutionSetting::Tick(float DeltaTime)
{	
	if (!ModalWidget.IsValid())
	{
		bShouldTick = false;
	}

	CurrentTime -= DeltaTime;
	if (bIsResolutionChangeConfirmed)
	{
		ModalWidget->DestroyWidget();
		ModalWidget.Reset();
		bShouldTick = false;
	}
	else if (CurrentTime < 0.f)
	{
		SetNewValue(CachedResolutionId);
		ApplySetting();
		
		ModalWidget->DestroyWidget();
		bShouldTick = false;
	}
	else
	{
		ModalWidget->SetParams(FModalParams(ConfirmationModalTitle, FormatModalText(CurrentTime)));
	}
}

ETickableTickType ULimenResolutionSetting::GetTickableTickType() const
{
	return ETickableTickType::Conditional;
}

bool ULimenResolutionSetting::IsTickable() const
{
	return bShouldTick;
}

TStatId ULimenResolutionSetting::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(ULimenResolutionSetting, STATGROUP_Tickables);
}

bool ULimenResolutionSetting::IsTickableWhenPaused() const
{
	return true;
}

bool ULimenResolutionSetting::IsTickableInEditor() const
{
	return false;
}

UWorld* ULimenResolutionSetting::GetTickableGameObjectWorld() const
{
	return FTickableGameObject::GetTickableGameObjectWorld();
}

void ULimenResolutionSetting::ApplySettingImplementation(const bool bUserRequest)
{
	// Super::ApplySettingImplementation(bUserRequest);
	
	const FIntPoint CurrentResolution = GEngine->GetGameUserSettings()->GetScreenResolution();
	CachedResolutionId = FName(FormatResolution(CurrentResolution.X, CurrentResolution.Y));
	
#if WITH_EDITOR
	if (bApplySettingInEditor)
#endif
	{
		GEngine->GetGameUserSettings()->SetScreenResolution(DeFormatResolution(GetCurrentValue().Id.ToString()));
		GEngine->GetGameUserSettings()->ApplySettings(false);

		if (!bUserRequest) { return; }
	
		// Display a modal for resolution confirmation (only if the user requested this change)
	
		ULimenModalsSubsystem* ModalsSubsystem = GetWorld()->GetGameInstance()->GetSubsystem<ULimenModalsSubsystem>();
		ModalWidget = ModalsSubsystem->DisplayConfirmationModal(FModalParams(ConfirmationModalTitle,
																			 FormatModalText(10.f)));
	
		if (ModalWidget.IsValid())
		{
			ModalWidget->OnModalResponseReceived.AddUObject(this, &ThisClass::ResolutionConfirmationReceived);
			CurrentTime = ResolutionChangeTimeout;
			bIsResolutionChangeConfirmed = false;
			bShouldTick = true;
		}
	}
}

FString ULimenResolutionSetting::FormatResolution(const FScreenResolutionRHI& InResolution)
{
	return FString::Printf(TEXT("%dx%d"), InResolution.Width, InResolution.Height);
}

FString ULimenResolutionSetting::FormatResolution(const uint32 Width, const uint32 Height)
{
	return FString::Printf(TEXT("%dx%d"), Width, Height);
}

FIntPoint ULimenResolutionSetting::DeFormatResolution(const FString& InResolutionString)
{
	int32 SplitIndex; InResolutionString.FindChar(TEXT('x'), SplitIndex);
	FString Width, Height;
	ULimenString::SplitStringAtIndex(InResolutionString, SplitIndex, Width, Height);
	check(Width.IsNumeric());
	check(Height.IsNumeric());
	
	FIntPoint Res;
	Res.X = FCString::Atoi(*Width);
	Res.Y = FCString::Atoi(*Height);
	return Res;
}

void ULimenResolutionSetting::OnWindowModeUpdated(const ULimenSetting* Setting)
{
	const auto* WindowModeSetting = Cast<ULimenWindowModeSetting>(Setting);
	CurrentWindowMode = WindowModeSetting->GetAppliedWindowMode();
	
	if (CurrentWindowMode == EWindowMode::Type::WindowedFullscreen || LastWindowMode == EWindowMode::Type::WindowedFullscreen)
	{
		SetDefaultValue();
		ApplySetting();
		OnSettingEditableStateChanged.Broadcast(this);
	}

	LastWindowMode = WindowModeSetting->GetAppliedWindowMode();
}

void ULimenResolutionSetting::OnMonitorDisplayUpdated(const ULimenSetting* Setting)
{
	FScreenResolutionArray SupportedResolutions;
	PossibleSelections.Empty();

	if (!GDynamicRHI->RHIGetAvailableResolutions(SupportedResolutions, true))
	{
		PossibleSelections.Reserve(1);
		PossibleSelections.Push(FSelectionSettingEntry(
			FText::AsCultureInvariant(FormatResolution(GSystemResolution.ResX, GSystemResolution.ResY))));
		return;
	}
	
	PossibleSelections.Reserve(SupportedResolutions.Num());
	for (FScreenResolutionRHI& SupportedResolution : SupportedResolutions)
	{
		PossibleSelections.Push(FSelectionSettingEntry(FText::AsCultureInvariant(FormatResolution(SupportedResolution))));
	}
	OnSettingPossibleValuesUpdated.Broadcast(this);
	
	SetNewValue(FSelectionSettingEntry::GetDeterministicId(FormatResolution(GSystemResolution.ResX, GSystemResolution.ResY)));
	ApplySetting();
}

void ULimenResolutionSetting::ResolutionConfirmationReceived(ULimenGenericModalWidget* ULimenGenericModalWidget, const bool bConfirmed)
{
	bIsResolutionChangeConfirmed = true;
}

FText ULimenResolutionSetting::FormatModalText(const float SecondsRemaining) const
{
	FNumberFormattingOptions FormatOptions;
	FormatOptions.AlwaysSign = false;
	FormatOptions.UseGrouping = false;
	FormatOptions.IndicateNearlyInteger = true;
	FormatOptions.RoundingMode = ERoundingMode::HalfFromZero;
	FormatOptions.MinimumIntegralDigits = 1;
	FormatOptions.MaximumIntegralDigits = 2;
	FormatOptions.MinimumFractionalDigits = 1;
	FormatOptions.MaximumFractionalDigits = 1;
	return FText::Format(ConfirmationModalText, FText::AsNumber(SecondsRemaining, &FormatOptions));
}


#undef LOCTEXT_NAMESPACE
