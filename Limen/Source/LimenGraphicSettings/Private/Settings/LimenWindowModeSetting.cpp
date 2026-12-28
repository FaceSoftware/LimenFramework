// Copyright Face Software. All Rights Reserved.


#include "Settings/LimenWindowModeSetting.h"

#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"


#define LOCTEXT_NAMESPACE "WindowModeSetting"


ULimenWindowModeSetting::ULimenWindowModeSetting()
{
	DevelopmentName = TEXT("setting_windowmode");
	Category = LOCTEXT("Category", "Display");
	DisplayName = LOCTEXT("DisplayName", "Window Mode");
	Description = LOCTEXT("Description", "Defines the window mode of the game.");
	
	const FSelectionSettingEntry Fullscreen(LOCTEXT("FullscreenEntry", "Fullscreen"));
	const FSelectionSettingEntry WindowedFullscreen(LOCTEXT("WindowedFullscreenEntry", "Windowed Fullscreen"));
	const FSelectionSettingEntry Windowed(LOCTEXT("WindowedEntry", "Windowed"));
	
	FullscreenOptionDisplayId = Fullscreen.Id;
	WindowedFullscreenOptionDisplayId = WindowedFullscreen.Id;
	WindowedOptionDisplayId = Windowed.Id;
	
	bUseFullscreen = true;
	bUseWindowedFullscreen = true;
	bUseWindowed = true;
	
	if (bUseFullscreen)			{ PossibleSelections.Add(Fullscreen);			}
	if (bUseWindowedFullscreen) { PossibleSelections.Add(WindowedFullscreen);	}
	if (bUseWindowed)			{ PossibleSelections.Add(Windowed);				}
	
	if (!PossibleSelections.IsEmpty()) { DefaultSelectionId = PossibleSelections[0].Id; }
	
#if WITH_EDITORONLY_DATA
	bApplySettingInEditor = false;
#endif
}

void ULimenWindowModeSetting::SetDefaults()
{
	check(GEngine)
	check(GEngine->GetGameUserSettings())
	check(!PossibleSelections.IsEmpty())
}

EWindowMode::Type ULimenWindowModeSetting::GetAppliedWindowMode() const
{
	if (GetCurrentValue().Id == FullscreenOptionDisplayId)			{ return EWindowMode::Fullscreen;			}
	if (GetCurrentValue().Id == WindowedFullscreenOptionDisplayId)	{ return EWindowMode::WindowedFullscreen;	}
	if (GetCurrentValue().Id == WindowedOptionDisplayId)			{ return EWindowMode::Windowed;				}
	
	checkNoEntry()
	return EWindowMode::Windowed;
}

void ULimenWindowModeSetting::ApplySettingImplementation(bool bUserRequest)
{
	// Super::ApplySettingImplementation(bUserRequest);
	
	check(GEngine)
	check(GEngine->GetGameUserSettings())
	
#if WITH_EDITOR
	if (bApplySettingInEditor)
#endif
	{
		GEngine->GetGameUserSettings()->SetFullscreenMode(UnFormatWindowMode(GetCurrentValue().Id));
		GEngine->GetGameUserSettings()->ApplySettings(false);
	}
}

FName ULimenWindowModeSetting::FormatWindowMode(const EWindowMode::Type InType) const
{
	switch (InType)
	{
	case EWindowMode::Fullscreen:			return FullscreenOptionDisplayId;
	case EWindowMode::WindowedFullscreen:	return WindowedFullscreenOptionDisplayId;
	case EWindowMode::Windowed:				return WindowedOptionDisplayId;
	default: break;
	}
	
	checkNoEntry()
	return FullscreenOptionDisplayId;
}

EWindowMode::Type ULimenWindowModeSetting::UnFormatWindowMode(const FName& InId) const
{
	if (InId == FullscreenOptionDisplayId)			{ return EWindowMode::Fullscreen; 			}
	if (InId == WindowedFullscreenOptionDisplayId)	{ return EWindowMode::WindowedFullscreen; 	}
	if (InId == WindowedOptionDisplayId)			{ return EWindowMode::Windowed; 			}
	
	checkNoEntry()
	return EWindowMode::Fullscreen;
}


#undef LOCTEXT_NAMESPACE
