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
#include "Settings/LimenDisplayMonitorSetting.h"
#include "Settings/LimenWindowModeSetting.h"
#include "Subsystems/LimenModalsSubsystem.h"
#include "Subsystems/LimenModularSettingsSubsystem.h"


#define LOCTEXT_NAMESPACE "ResolutionSetting"


// Initializes resolution metadata and confirmation-modal defaults.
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

// Binds to window-mode and monitor changes so the available resolutions stay relevant.
void ULimenResolutionSetting::NotifySubsystemInitialized(ULimenModularSettingsSubsystem* ModularSettingsSubsystem)
{
	Super::NotifySubsystemInitialized(ModularSettingsSubsystem);

	if (ULimenSetting* WindowModeSetting = ModularSettingsSubsystem->GetItem<ULimenSetting>(ULimenWindowModeSetting::StaticClass()))
	{
		WindowModeSetting->OnSettingApplied.AddUObject(this, &ThisClass::OnWindowModeApplied);
	}
	
	if (ULimenSetting* MonitorDisplaySetting = ModularSettingsSubsystem->GetItem<ULimenSetting>(ULimenDisplayMonitorSetting::StaticClass()))
	{
		MonitorDisplaySetting->OnSettingApplied.AddUObject(this, &ThisClass::OnMonitorDisplayApplied);
	}
}

// Resolution cannot be selected while windowed fullscreen is active.
bool ULimenResolutionSetting::CanEdit() const
{
	return CurrentWindowMode != EWindowMode::WindowedFullscreen;
}

// Refreshes the supported resolutions and notifies listeners of the new choices.
void ULimenResolutionSetting::SetDefaults()
{
	RepopulateResolutions();	
	OnSettingPossibleValuesUpdated.Broadcast(this);
}

// Updates the confirmation countdown and handles confirmation or automatic rollback.
void ULimenResolutionSetting::Tick(float DeltaTime)
{	
	if (!ModalWidget.IsValid())
	{
		bShouldTick = false;
		return;
	}

	CurrentTime -= DeltaTime;
	if (bIsResolutionChangeConfirmed)
	{
		ModalWidget->HideAndRemoveFromParent();
		ModalWidget.Reset();
		bShouldTick = false;
	}
	else if (CurrentTime < 0.f)
	{
		SetNewValue(CachedResolutionId);
		ApplySetting();
		
		ModalWidget->HideAndRemoveFromParent();
		bShouldTick = false;
	}
	else
	{
		ModalWidget->SetParams(FModalParams(ConfirmationModalTitle, FormatModalText(CurrentTime)));
	}
}

// Uses conditional ticking so the setting only ticks while a confirmation is pending.
ETickableTickType ULimenResolutionSetting::GetTickableTickType() const
{
	return ETickableTickType::Conditional;
}

// Reports whether the confirmation flow currently requires ticking.
bool ULimenResolutionSetting::IsTickable() const
{
	return bShouldTick;
}

// Supplies the stat identifier used to track this tickable object.
TStatId ULimenResolutionSetting::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(ULimenResolutionSetting, STATGROUP_Tickables);
}

// Keeps the confirmation timeout active while gameplay is paused.
bool ULimenResolutionSetting::IsTickableWhenPaused() const
{
	return true;
}

// Prevents confirmation countdown ticking in the editor.
bool ULimenResolutionSetting::IsTickableInEditor() const
{
	return false;
}

// Returns the world associated with this tickable setting.
UWorld* ULimenResolutionSetting::GetTickableGameObjectWorld() const
{
	return FTickableGameObject::GetTickableGameObjectWorld();
}

// Applies the selected resolution and requests confirmation for user-initiated changes.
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

// Converts an RHI resolution to the selection identifier format.
FString ULimenResolutionSetting::FormatResolution(const FScreenResolutionRHI& InResolution)
{
	return FString::Printf(TEXT("%dx%d"), InResolution.Width, InResolution.Height);
}

// Converts width and height values to the selection identifier format.
FString ULimenResolutionSetting::FormatResolution(const uint32 Width, const uint32 Height)
{
	return FString::Printf(TEXT("%dx%d"), Width, Height);
}

// Parses a resolution identifier into its width and height components.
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

// Updates editability and resets the resolution when windowed-fullscreen status changes.
void ULimenResolutionSetting::OnWindowModeApplied(const ULimenSetting* Setting)
{
	const auto* WindowModeSetting = Cast<ULimenWindowModeSetting>(Setting);
	CurrentWindowMode = WindowModeSetting->GetAppliedWindowMode();
	if (CurrentWindowMode == LastWindowMode) { return; }
	
	if (CurrentWindowMode == EWindowMode::Type::WindowedFullscreen || LastWindowMode == EWindowMode::Type::WindowedFullscreen)
	{
		SetDefaultValue();
		ApplySetting();
		OnSettingEditableStateChanged.Broadcast(this);
	}

	LastWindowMode = WindowModeSetting->GetAppliedWindowMode();
}

// Rebuilds the resolution choices after the active monitor changes.
void ULimenResolutionSetting::OnMonitorDisplayApplied(const ULimenSetting* Setting)
{
	RepopulateResolutions();
	
	OnSettingPossibleValuesUpdated.Broadcast(this);
	
	ApplySetting();
}

// Records the user's modal response and triggers immediate rollback when declined.
void ULimenResolutionSetting::ResolutionConfirmationReceived(ULimenGenericModalWidget* ULimenGenericModalWidget, const bool bConfirmed)
{
	bIsResolutionChangeConfirmed = bConfirmed;
	if (!bConfirmed)
	{
		CurrentTime = -1.f;
	}
}

// Populates choices from RHI-supported resolutions, falling back to desktop size.
void ULimenResolutionSetting::RepopulateResolutions()
{
	PossibleSelections.Empty();
	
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
		DefaultSelectionId = PossibleSelections.Last().Id;
	}
	else
	{
		const FIntPoint DesktopResolution = GEngine->GetGameUserSettings()->GetDesktopResolution();
		const FString FormattedSystemResolution = FormatResolution(DesktopResolution.X, DesktopResolution.Y);
	
		FSelectionSettingEntry DefaultEntry;
		DefaultEntry.Id = FName(FormattedSystemResolution);
		DefaultEntry.SettingEntryDisplayText = FText::AsCultureInvariant(FormattedSystemResolution);
		
		PossibleSelections.Push(DefaultEntry);
		DefaultSelectionId = DefaultEntry.Id;
	}
}

// Inserts a formatted remaining-time value into the confirmation message.
FText ULimenResolutionSetting::FormatModalText(const float SecondsRemaining) const
{
	FNumberFormattingOptions FormatOptions;
	FormatOptions.AlwaysSign = false;
	FormatOptions.UseGrouping = false;
	FormatOptions.IndicateNearlyInteger = true;
	FormatOptions.RoundingMode = ERoundingMode::HalfFromZero;
	FormatOptions.MinimumIntegralDigits = 1;
	FormatOptions.MaximumIntegralDigits = 2;
	FormatOptions.MinimumFractionalDigits = 0;
	FormatOptions.MaximumFractionalDigits = 0;
	return FText::Format(ConfirmationModalText, FText::AsNumber(SecondsRemaining, &FormatOptions));
}


#undef LOCTEXT_NAMESPACE
