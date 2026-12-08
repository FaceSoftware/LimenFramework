// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Subsystems/LimenDialogueSubsystem.h"
#include "LimenDialogueSpeakerComponent.generated.h"


class FDialogueEndEvent;
class UDataTable;

/**
 * @brief Represents an entity (identified by its ID) that emits dialogue,
 * such as a radio or device—not necessarily a character.
 * The actual dialogue participants are defined in the dialogue DataTable.
 * For example, if a radio plays a conversation, the radio is the speaker, not the people speaking in the dialogue.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LIMENSUBTITLES_API ULimenDialogueSpeakerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Creates a dialogue speaker component. */
	ULimenDialogueSpeakerComponent();
	/** Registers this speaker with the world dialogue subsystem. */
	virtual void BeginPlay() override;
	/** Unregisters this speaker from the world dialogue subsystem. */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Returns the tagged audio component used to emit dialogue. */
	UActorComponent* GetDialogueAudioComponent() const;

	/** Sets this speaker's unique dialogue identifier before registration. */
	void SetSpeakerID(const FName& NewSpeakerID);
	/** Returns this speaker's dialogue identifier. */
	const FName& GetSpeakerID() const;

	/** Starts playback for the supplied dialogue table. */
	UFUNCTION(BlueprintCallable)
	void PlayDialogue(const UDataTable* InDialogueData, const FDialogueEndEvent OnDialogueEnd);

protected:
	/** Speaker identifier used to register this component. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FName SpeakerID;
	/** Component tag used to locate the dialogue audio component. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FName DialogueAudioComponentTag;

	/** Registers this speaker when it is ready to participate. */
	virtual void RegisterSpeaker();
	/** Removes this speaker's subsystem registration. */
	virtual void UnRegisterSpeaker();

private:
	/** Cached weak reference to the tagged dialogue audio component. */
	mutable TWeakObjectPtr<UActorComponent> DialogueAudioComponent;
	/** Whether this component currently owns a subsystem registration. */
	bool bIsRegisteredWithSubsystem;
};
