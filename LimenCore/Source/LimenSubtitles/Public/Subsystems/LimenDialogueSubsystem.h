// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Templates/SubclassOf.h"
#include "UObject/StrongObjectPtr.h"
#include "Utils/TAtomicArray.h"
#include "LimenDialogueSubsystem.generated.h"


class UDialoguePlayerBase;
class UDataTable;
struct FDataTableRowHandle;
class ULimenSubtitle;
class ULimenSubtitleDisplay;
struct FLimenDialogueCue;


DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDialogueEventData, const UDataTable*, DialogueData);
DECLARE_DYNAMIC_DELEGATE(FDialogueEndEvent);

/** World subsystem coordinating dialogue players, speakers, and subtitle display. */
UCLASS()
class LIMENSUBTITLES_API ULimenDialogueSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Broadcast when a dialogue table finishes playing. */
	UPROPERTY(BlueprintAssignable)
	FDialogueEventData OnDialogueEnd;

	/** Creates the dialogue subsystem with default timing values. */
	ULimenDialogueSubsystem();

	/** Loads dialogue and subtitle configuration. */
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	/** Stops active dialogue and releases world-owned state. */
	virtual void Deinitialize() override;

	/** Registers an audio component for a speaker identifier. */
	UFUNCTION(BlueprintCallable)
	bool RegisterSpeaker(const FName SpeakerId, UActorComponent* SpeakerComponent);
	/** Finds the component registered for a speaker identifier. */
	UFUNCTION(BlueprintCallable)
	UActorComponent* GetSpeakerComponent(const FName SpeakerId) const;
	/** Finds and casts the component registered for a speaker identifier. */
	template<typename T>
	T* GetSpeakerComponent(const FName& SpeakerId) const
	{
		return CastChecked<T>(GetSpeakerComponent(SpeakerId), ECastCheckedType::NullAllowed);
	}

	/** Stops the dialogue session with the supplied player identifier. */
	UFUNCTION(BlueprintCallable)
	void StopDialogue(const FGuid& DialogueId);
	/** Starts dialogue and invokes a Blueprint callback when it finishes. */
	UFUNCTION(BlueprintCallable, DisplayName="Play Dialogue")
	UPARAM(DisplayName="Dialogue Id") FGuid BP_PlayDialogue(const UDataTable* InDialogueData, const FDialogueEndEvent OnFinished);
	/** Starts dialogue with a native completion callback. */
	FGuid PlayDialogue(const UDataTable* InDialogueData, const TFunction<void()>& OnFinished);
	/** Starts dialogue and returns its player identifier. */
	FGuid PlayDialogue(const UDataTable* InDialogueData);
	/** Removes a speaker registration by identifier. */
	UFUNCTION(BlueprintCallable)
	void UnregisterSpeaker(const FName SpeakerId);
	/** Removes all registered speakers. */
	UFUNCTION(BlueprintCallable)
	void UnregisterAllSpeakers();

protected:
	/** Creates configured subtitle display UI when world play begins. */
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

private:
	/** Completion callbacks and player identity for one dialogue table. */
	struct FDialogueCallbacks
	{
		/** Creates an unbound callback record. */
		FDialogueCallbacks() = default;
		/** Releases this callback record. */
		~FDialogueCallbacks() = default;

		/** Creates a callback record for the given dialogue table. */
		explicit FDialogueCallbacks(const UDataTable* InDialogueData)
		{
			DialogueData = InDialogueData;
		}

		/** Invokes all callbacks stored in this record. */
		void FireCallbacks()
		{
			for (TFunction<void()>& Callback : Callbacks)
			{
				if (Callback.IsSet()) Callback();
			}
		}

		/** Tests whether this record refers to the given table. */
		bool operator==(const UDataTable* Test) const
		{
			return Test == DialogueData;
		}
		
		/** Tests whether this record refers to a different table. */
		bool operator!=(const UDataTable* Test) const
		{
			return Test != DialogueData;
		}

		/** Dialogue table associated with these callbacks. */
		mutable const UDataTable* DialogueData;
		/** Player session associated with these callbacks. */
		FGuid PlayerId;
		/** Completion callbacks awaiting this dialogue's finish. */
		TArray<TFunction<void()>> Callbacks;
	};
	/** Retained objects and timers associated with an active dialogue session. */
	struct FCompleteDialogueData
	{
		/** Subtitle widget retained during playback. */
		TStrongObjectPtr<ULimenSubtitle> Subtitle;
		/** Dialogue table retained during playback. */
		TStrongObjectPtr<const UDataTable> Data;
		/** Player associated with this playback record. */
		TWeakObjectPtr<UDialoguePlayerBase> DialoguePlayer;
		/** Timer delaying dialogue playback. */
		FTimerHandle DialogueTimer;
		/** Timer delaying subtitle display. */
		FTimerHandle SubtitleTimer;
	};
	
	/** Configured class of the subtitle display widget. */
	TSoftClassPtr<ULimenSubtitleDisplay> SubtitleDisplayWidgetClass;
	/** Configured class instantiated for subtitle sequences. */
	TSubclassOf<ULimenSubtitle> SubtitleWidgetClass;

	/** Configured class used to play dialogue tables. */
	TSubclassOf<UDialoguePlayerBase> DialoguePlayerClass;
	/** Strong references to currently active dialogue players. */
	TArray<TStrongObjectPtr<UDialoguePlayerBase>> DialoguePlayers;
	/** Per-session timers and retained dialogue objects. */
	TArray<FCompleteDialogueData> CompleteDialogueData;

	/** Configured delay before subtitles are shown. */
	float SubtitlesDelay;
	/** Configured delay before dialogue playback begins. */
	float DialogueDelay;
	/** Whether subsystem teardown has started. */
	bool bHasDeinitialized = false;
	
	/** Active subtitle display widget. */
	UPROPERTY()
	TObjectPtr<ULimenSubtitleDisplay> SubtitleDisplayWidget;

	/** Registered speaker components keyed by speaker identifier. */
	TMap<FName, TWeakObjectPtr<UActorComponent>> SpeakersMap;
	/** Completion callbacks indexed by dialogue player. */
	TAtomicArray<FDialogueCallbacks> DialogueEndCallbacks;

	/** Removes completed player state and broadcasts completion. */
	void DialogueFinished(UDialoguePlayerBase* DialoguePlayer);

	/** Adds a subtitle widget to the display. */
	void DisplaySubtitles(ULimenSubtitle* Subtitle);
	/** Begins dialogue playback on its player. */
	void DisplayDialogue(UDialoguePlayerBase* DialoguePlayer, const UDataTable* InDialogueData);
};
