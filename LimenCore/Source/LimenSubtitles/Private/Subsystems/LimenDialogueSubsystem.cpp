// Copyright © 2024 FaceSoftware. All rights reserved.


#include "Subsystems/LimenDialogueSubsystem.h"

#include "TimerManager.h"
#include "BlueprintLibraries/LimenCoreStatics.h"
#include "Developer/LimenSubtitlesDeveloperSettings.h"
#include "DialoguePlayer/DialoguePlayerBase.h"
#include "Engine/DataTable.h"
#include "LogMacros/LimenLogMacros.h"
#include "UMG/LimenSubtitle.h"
#include "UMG/LimenSubtitleDisplay.h"


ULimenDialogueSubsystem::ULimenDialogueSubsystem() : Super(), SubtitlesDelay(0), DialogueDelay(0)
{
}

void ULimenDialogueSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	bHasDeinitialized = false;

	auto* Settings = GetDefault<ULimenSubtitlesDeveloperSettings>();

	SubtitleDisplayWidgetClass = Settings->SubtitleDisplayWidgetClass;
	SubtitleWidgetClass = Settings->SubtitleWidgetClass;
	DialoguePlayerClass = Settings->DialoguePlayerClass;
	SubtitlesDelay = Settings->SubtitlesDelay;
	DialogueDelay = Settings->DialogueDelay;
}

void ULimenDialogueSubsystem::Deinitialize()
{
	bHasDeinitialized = true;
	GetWorldRef().GetTimerManager().ClearAllTimersForObject(this);
	auto Players = MoveTemp(DialoguePlayers);
	for (auto& Player : Players)
	{
		Player->StopDialogue();
		Player->FinishPlayDialogue();
	}
	CompleteDialogueData.Empty();
	SpeakersMap.Empty();
	for (int32 Index = DialogueEndCallbacks.Copy().Num() - 1; Index >= 0; --Index)
	{
		DialogueEndCallbacks.PopAt(Index);
	}
	
	if (SubtitleDisplayWidget != nullptr)
	{
		SubtitleDisplayWidget->InstantlyRemoveFromParent();
		SubtitleDisplayWidget = nullptr;
	}
	
	Super::Deinitialize();
}

bool ULimenDialogueSubsystem::RegisterSpeaker(const FName SpeakerId, UActorComponent* SpeakerComponent)
{
	if (bHasDeinitialized || SpeakerId.IsNone() || !IsValid(SpeakerComponent)) return false;

	const bool bIsUnique = !GetSpeakerComponent(SpeakerId);
	if (!bIsUnique) return false;
	
	SpeakersMap.Add(SpeakerId, TWeakObjectPtr(SpeakerComponent));
	LimenLog(this, FString::Printf(TEXT("Registered new speaker with id: %s"), *SpeakerId.ToString()), ELogType::Log, false);

	return true;
}

UActorComponent* ULimenDialogueSubsystem::GetSpeakerComponent(const FName SpeakerId) const
{
	if (SpeakersMap.Find(SpeakerId))
	{
		return SpeakersMap[SpeakerId].Get();
	}

	return nullptr;
}

void ULimenDialogueSubsystem::StopDialogue(const FGuid& DialogueId)
{
	const int32 DialoguePlayerIndex = DialoguePlayers.IndexOfByPredicate([this, &DialogueId] (const TStrongObjectPtr<UDialoguePlayerBase>& Test)
	{
		return Test->GetPlayerId() == DialogueId;
	});
	if (DialoguePlayerIndex == INDEX_NONE) return;

	const TStrongObjectPtr<UDialoguePlayerBase> Player = DialoguePlayers[DialoguePlayerIndex];
	Player->StopDialogue();
	Player->FinishPlayDialogue();
	DialogueFinished(Player.Get());
}

FGuid ULimenDialogueSubsystem::BP_PlayDialogue(const UDataTable* InDialogueData, const FDialogueEndEvent OnFinished)
{
	return PlayDialogue(InDialogueData, [OnFinished] { OnFinished.ExecuteIfBound(); });
}

FGuid ULimenDialogueSubsystem::PlayDialogue(const UDataTable* InDialogueData, const TFunction<void()>& OnFinished)
{
	const FGuid DialogueId = PlayDialogue(InDialogueData);
	
	if (DialogueId.IsValid() && OnFinished.IsSet())
	{
		const bool bStillPlaying = DialoguePlayers.ContainsByPredicate([&DialogueId](const TStrongObjectPtr<UDialoguePlayerBase>& Player)
		{
			return Player->GetPlayerId() == DialogueId;
		});
		if (!bStillPlaying)
		{
			OnFinished();
			return DialogueId;
		}
		FDialogueCallbacks CallbackData(InDialogueData);
		CallbackData.PlayerId = DialogueId;
		CallbackData.Callbacks.Push(OnFinished);
		DialogueEndCallbacks.Insert(CallbackData);
	}

	return DialogueId;
}

FGuid ULimenDialogueSubsystem::PlayDialogue(const UDataTable* InDialogueData)
{
	if (bHasDeinitialized) return FGuid();
	if (InDialogueData == nullptr || !InDialogueData->RowStruct || !InDialogueData->RowStruct->IsChildOf(FLimenDialogueCue::StaticStruct()))
	{
		LIMEN_LOG(LogLimen, Error, this, TEXT("Invalid subtitle struct."));
		return FGuid();
	}
	
	if (!DialoguePlayerClass || DialoguePlayerClass->HasAnyClassFlags(CLASS_Abstract) || !GetWorld()) return FGuid();

	auto* DialoguePlayer = NewObject<UDialoguePlayerBase>(this, DialoguePlayerClass);
	DialoguePlayer->SubscribeToFinishEvent(this, &ThisClass::DialogueFinished);
	DialoguePlayers.Push(TStrongObjectPtr(DialoguePlayer));

	ULimenSubtitle* TempSubtitleWidget = SubtitleWidgetClass ? CreateWidget<ULimenSubtitle>(GetWorld(), SubtitleWidgetClass) : nullptr;
	if (TempSubtitleWidget) TempSubtitleWidget->SetSubtitleData(InDialogueData);

	FCompleteDialogueData NewData;
	NewData.DialoguePlayer = DialoguePlayer;
	NewData.Subtitle.Reset(TempSubtitleWidget);
	NewData.Data.Reset(InDialogueData);
	CompleteDialogueData.Push(MoveTemp(NewData));
	const FGuid PlayerId = DialoguePlayer->GetPlayerId();


	LIMEN_LOG(LogLimen, Log, this, TEXT("Instanced new dialogue player. Currently there are %d total instances."), DialoguePlayers.Num())
	
	if (!FMath::IsFinite(DialogueDelay) || DialogueDelay <= 0.f)
	{
		DisplayDialogue(DialoguePlayer, InDialogueData);
	}
	else
	{
		const FTimerDelegate Delegate = FTimerDelegate::CreateUObject(this, &ThisClass::DisplayDialogue, DialoguePlayer, InDialogueData);
		GetWorldRef().GetTimerManager().SetTimer(CompleteDialogueData.Last().DialogueTimer, Delegate, DialogueDelay, false);
	}

	
	const int32 DataIndex = CompleteDialogueData.IndexOfByPredicate([DialoguePlayer](const FCompleteDialogueData& Data)
	{
		return Data.DialoguePlayer.Get() == DialoguePlayer;
	});
	if (DataIndex == INDEX_NONE) return PlayerId;
	if (!FMath::IsFinite(SubtitlesDelay) || SubtitlesDelay <= 0.f)
	{
		DisplaySubtitles(TempSubtitleWidget);
	}
	else
	{
		const FTimerDelegate Delegate = FTimerDelegate::CreateUObject(this, &ThisClass::DisplaySubtitles, TempSubtitleWidget);
		GetWorldRef().GetTimerManager().SetTimer(CompleteDialogueData[DataIndex].SubtitleTimer, Delegate, SubtitlesDelay, false);
	}

	return PlayerId;
}

void ULimenDialogueSubsystem::UnregisterSpeaker(const FName SpeakerId)
{
	SpeakersMap.Remove(SpeakerId);
}

void ULimenDialogueSubsystem::UnregisterAllSpeakers()
{
	SpeakersMap.Empty();
}

void ULimenDialogueSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	if (!SubtitleDisplayWidgetClass.IsNull())
	{
		SubtitleDisplayWidget = CreateWidget<ULimenSubtitleDisplay>(&InWorld, SubtitleDisplayWidgetClass.LoadSynchronous());
		if (SubtitleDisplayWidget) SubtitleDisplayWidget->ShowWidget();
	}
}

void ULimenDialogueSubsystem::DialogueFinished(UDialoguePlayerBase* DialoguePlayer)
{
	const int32 Index = DialoguePlayers.IndexOfByPredicate([&DialoguePlayer] (const TStrongObjectPtr<UDialoguePlayerBase>& Test)
	{
		return Test.Get() == DialoguePlayer;
	});

	if (DialoguePlayers.IsValidIndex(Index))
	{
		const TStrongObjectPtr<UDialoguePlayerBase> Player = DialoguePlayers[Index];
		const UDataTable* Data = Player->GetDialogueData();
		const int32 DataIndex = CompleteDialogueData.IndexOfByPredicate([DialoguePlayer](const FCompleteDialogueData& Entry)
		{
			return Entry.DialoguePlayer.Get() == DialoguePlayer;
		});
		TStrongObjectPtr<const UDataTable> DataOwner;
		if (CompleteDialogueData.IsValidIndex(DataIndex))
		{
			FCompleteDialogueData Entry = MoveTemp(CompleteDialogueData[DataIndex]);
			CompleteDialogueData.RemoveAt(DataIndex);
			DataOwner = MoveTemp(Entry.Data);
			Data = DataOwner.Get();
			GetWorldRef().GetTimerManager().ClearTimer(Entry.DialogueTimer);
			GetWorldRef().GetTimerManager().ClearTimer(Entry.SubtitleTimer);
			if (SubtitleDisplayWidget && Entry.Subtitle.Get()) SubtitleDisplayWidget->RemoveSubtitle(Entry.Subtitle.Get());
		}
		DialoguePlayers.RemoveAt(Index);

		int32 CallbackDataIndex;
		{
			const TArray<FDialogueCallbacks> CallbacksCopy = DialogueEndCallbacks.Copy();
			CallbackDataIndex = CallbacksCopy.IndexOfByPredicate([DialoguePlayer](const FDialogueCallbacks& Callback)
			{
				return Callback.PlayerId == DialoguePlayer->GetPlayerId();
			});
		}

		FDialogueCallbacks CallbackData;
		if (CallbackDataIndex != INDEX_NONE) CallbackData = DialogueEndCallbacks.PopAt(CallbackDataIndex);
		OnDialogueEnd.Broadcast(Data);
		if (CallbackDataIndex != INDEX_NONE)
		{
			CallbackData.FireCallbacks();
		}
	}
}

void ULimenDialogueSubsystem::DisplaySubtitles(ULimenSubtitle* Subtitle)
{
	if (SubtitleDisplayWidget != nullptr && IsValid(Subtitle)) SubtitleDisplayWidget->AddSubtitle(Subtitle);
}

void ULimenDialogueSubsystem::DisplayDialogue(UDialoguePlayerBase* DialoguePlayer, const UDataTable* InDialogueData)
{
	DialoguePlayer->PlayDialogue(InDialogueData);
}

