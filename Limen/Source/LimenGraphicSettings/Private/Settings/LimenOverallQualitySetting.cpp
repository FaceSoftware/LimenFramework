// Copyright Face Software. All Rights Reserved.


#include "Settings/LimenOverallQualitySetting.h"

#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"
#if WITH_EDITOR
#include "Kismet/KismetSystemLibrary.h"
#endif
#include "Subsystems/LimenModalsSubsystem.h"
#include "Utils/LimenUtils.h"


#define LOCTEXT_NAMESPACE "OverallQualitySetting"


ULimenOverallQualitySetting::ULimenOverallQualitySetting()
{
	DevelopmentName = TEXT("setting_overallquality");
	Category = LOCTEXT("Category", "Graphics");
	DisplayName = LOCTEXT("DisplayName", "Overall Quality");
	Description = LOCTEXT("Description", "Overall graphics quality.");
	
	const FSelectionSettingEntry LowQualityLevelEntry(LOCTEXT("LowQualityLevelEntry", "Low"), LOCTEXT("LowQualityLevelEntryDescription", "Low quality preset."));
	{
		LowQualityLevels.Id						= LowQualityLevelEntry.Id;
		LowQualityLevels.QualityLevels			= FBPQualityLevels::MakeFromQualityLevel(EBPQualityLevel::Low);
		
		// Dynamic shadows on Low are non-existent...
		LowQualityLevels.QualityLevels.ShadowQuality = static_cast<int32>(EBPQualityLevel::Medium);
	}

	const FSelectionSettingEntry MediumQualityLevelEntry(LOCTEXT("MediumQualityLevelEntry", "Medium"), LOCTEXT("MediumQualityLevelEntryDescription", "Medium quality preset."));
	{
		MediumQualityLevels.Id					= MediumQualityLevelEntry.Id;
		MediumQualityLevels.QualityLevels		= FBPQualityLevels::MakeFromQualityLevel(EBPQualityLevel::Medium);
	}
	
	const FSelectionSettingEntry HighQualityLevelEntry(LOCTEXT("HighQualityLevelEntry", "High"), LOCTEXT("HighQualityLevelEntryDescription", "High quality preset."));
	{
		HighQualityLevels.Id					= HighQualityLevelEntry.Id;
		HighQualityLevels.QualityLevels			= FBPQualityLevels::MakeFromQualityLevel(EBPQualityLevel::High);
	}
	
	const FSelectionSettingEntry EpicQualityLevelEntry(LOCTEXT("EpicQualityLevelEntry", "Epic"), LOCTEXT("EpicQualityLevelEntryDescription", "Epic quality preset."));
	{
		EpicQualityLevels.Id					= EpicQualityLevelEntry.Id;
		EpicQualityLevels.QualityLevels			= FBPQualityLevels::MakeFromQualityLevel(EBPQualityLevel::Epic);
	}
	
	const FSelectionSettingEntry CinematicQualityLevelEntry(LOCTEXT("CinematicQualityLevelEntry", "Cinematic"), LOCTEXT("CinematicQualityLevelEntryDescription", "Cinematic quality preset."));
	{
		CinematicQualityLevels.Id				= CinematicQualityLevelEntry.Id;
		CinematicQualityLevels.QualityLevels	= FBPQualityLevels::MakeFromQualityLevel(EBPQualityLevel::Cinematic);
	}
	
	bUseCinematicQualityLevel = false;
	
	PossibleSelections.Push(LowQualityLevelEntry);
	PossibleSelections.Push(MediumQualityLevelEntry);
	PossibleSelections.Push(HighQualityLevelEntry);
	PossibleSelections.Push(EpicQualityLevelEntry);
	
	DefaultSelectionId = HighQualityLevelEntry.Id;
}

void ULimenOverallQualitySetting::SetDefaults()
{
	PossibleSelections.RemoveAll([this](const FSelectionSettingEntry& Entry) { return Entry.Id == CinematicQualityLevels.Id; });
	
	if (bUseCinematicQualityLevel)
	{
		FSelectionSettingEntry CinematicQualityLevelEntry(LOCTEXT("CinematicQualityLevelEntry", "Cinematic"), LOCTEXT("CinematicQualityLevelEntryDescription", "Cinematic quality preset."));
		CinematicQualityLevelEntry.Id = CinematicQualityLevels.Id;
		PossibleSelections.Push(CinematicQualityLevelEntry);
	}
}

void ULimenOverallQualitySetting::ApplySettingImplementation(bool bUserRequest)
{
	// Super::ApplySettingImplementation(bUserRequest);
	
	const EBPQualityLevel CurrentValueLevel = UnFormatQualitySetting(GetCurrentValue().Id);
	const FBPQualityLevels UserExposedQualityLevel = GetDesiredQualityLevels(CurrentValueLevel);
	Scalability::FQualityLevels RawQualityLevel = UserExposedQualityLevel.ToRawStruct();
	
	// This setting should not control the Resolution Quality, so we preserve it.
	RawQualityLevel.ResolutionQuality = Scalability::GetQualityLevels().ResolutionQuality;
	
	GEngine->GetGameUserSettings()->ScalabilityQuality = RawQualityLevel;
	GEngine->GetGameUserSettings()->ApplySettings(true);
	GEngine->GetGameUserSettings()->SaveSettings();
	
	if (bUserRequest)
	{
		IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(DiscardUnusedQualityCVarName);
		check(CVar)
		
		if (CVar->GetBool())
		{
			if (auto* ModalsSubsystem = GetWorld()->GetGameInstance()->GetSubsystem<ULimenModalsSubsystem>())
			{
				FModalParams Params;
				Params.Title = LOCTEXT("QualityChangeRestartModalTitle", "Restart Required");
				Params.Content = LOCTEXT("QualityChangeRestartModalContent",
				                         "A restart is required to apply quality changes. Do you want to restart now?");
				
				ULimenGenericModalWidget* Modal = ModalsSubsystem->DisplayConsentModal(Params);
				Modal->OnModalResponseReceived.AddLambda([] (ULimenGenericModalWidget* ModalWidget, bool bAccepted)
				{
					if (ModalWidget) { ModalWidget->HideWidget(); }
					if (bAccepted)
					{
#if WITH_EDITOR
						UKismetSystemLibrary::QuitGame(ModalWidget, nullptr, EQuitPreference::Quit, false);
#else
						Limen::Process::RestartApplication();
#endif
					}
				});
			}
		}		
	}
}

EBPQualityLevel ULimenOverallQualitySetting::UnFormatQualitySetting(const FName& SelectionId) const
{
	if (SelectionId == LowQualityLevels.Id)			{ return EBPQualityLevel::Low;			}
	if (SelectionId == MediumQualityLevels.Id)		{ return EBPQualityLevel::Medium;		}
	if (SelectionId == HighQualityLevels.Id)		{ return EBPQualityLevel::High;			}
	if (SelectionId == EpicQualityLevels.Id)		{ return EBPQualityLevel::Epic;			}
	if (SelectionId == CinematicQualityLevels.Id)	{ return EBPQualityLevel::Cinematic;	}
	
	checkNoEntry()
	return EBPQualityLevel::Low;
}

FBPQualityLevels ULimenOverallQualitySetting::GetDesiredQualityLevels(const EBPQualityLevel Level) const
{
	switch (Level)
	{
	case EBPQualityLevel::Low:			return LowQualityLevels.QualityLevels;
	case EBPQualityLevel::Medium:		return MediumQualityLevels.QualityLevels;
	case EBPQualityLevel::High: 		return HighQualityLevels.QualityLevels;
	case EBPQualityLevel::Epic: 		return EpicQualityLevels.QualityLevels;
	case EBPQualityLevel::Cinematic: 	return CinematicQualityLevels.QualityLevels;
	}
	
	checkNoEntry()
	return LowQualityLevels.QualityLevels;
}


#undef LOCTEXT_NAMESPACE
