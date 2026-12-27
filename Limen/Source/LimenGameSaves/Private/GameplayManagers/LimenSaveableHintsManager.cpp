// Copyright Face Software. All Rights Reserved.


#include "GameplayManagers/LimenSaveableHintsManager.h"

#include "LogMacros/LimenLogMacros.h"
#include "Objects/LimenHint.h"
#include "Subsystems/LimenGameSaveSubsystem.h"


void ALimenSaveableHintsManager::BeginPlay()
{
	Super::BeginPlay();
	
	if (const ULimenGameSaveSubsystem* GameSaveSubsystem = GetWorld()->GetGameInstance()->GetSubsystem<ULimenGameSaveSubsystem>();
		!GameSaveSubsystem->HasLoadedGameData())
	{
		SaveHints();
		SetupRemoveStaleHints();
	}
}

bool ALimenSaveableHintsManager::ShouldLoadData() const
{
	return true;
}

void ALimenSaveableHintsManager::PreDataSaved()
{
}

bool ALimenSaveableHintsManager::ShouldSaveData() const
{
	return true;
}

void ALimenSaveableHintsManager::PostDataLoaded()
{
	LoadSavedHints();
	SetupRemoveStaleHints();
}

FName ALimenSaveableHintsManager::GetUniqueDeterministicId() const
{
	return NAME_None;
}

void ALimenSaveableHintsManager::PostDataSaved()
{
}

void ALimenSaveableHintsManager::PreDataLoaded()
{
}

void ALimenSaveableHintsManager::LoadSavedHints()
{
	HintClasses.Empty(SavedHintClasses.Num());
	for (auto& ClassPath : SavedHintClasses)
	{
		UClass* Loaded = ClassPath.TryLoadClass<ULimenHint>();
		if (!Loaded)
		{
			LIMEN_LOG(LogLimen, Warning, this, TEXT("Failed to load saved hint class: %s"), *ClassPath.ToString());
			continue;
		}
		HintClasses.Push(TSoftClassPtr<ULimenHint>(Loaded));
	}
	
	InitializeHints();
}

void ALimenSaveableHintsManager::SaveHints()
{
	SavedHintClasses.Empty(HintClasses.Num());
	for (auto& HintClass : HintClasses)
	{
		check(!HintClass.IsNull());
		FSoftClassPath HintClassPath(HintClass.LoadSynchronous());
		SavedHintClasses.Push(HintClassPath);
	}
	
	InitializeHints();
}

void ALimenSaveableHintsManager::SetupRemoveStaleHints()
{
	for (TStrongObjectPtr<ULimenHint>& Hint : Hints)
	{
		Hint->OnHintDismissed.AddWeakLambda(this, [this, HintClassPath = FSoftClassPath(Hint->GetClass())]
		{
			SavedHintClasses.Remove(HintClassPath);
		});
	}
}
