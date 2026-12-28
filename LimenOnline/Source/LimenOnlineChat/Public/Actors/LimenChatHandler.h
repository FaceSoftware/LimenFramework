// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Actors/LimenGameplayActor.h"
#include "Actors/LimenGameplayManager.h"
#include "Net/Serialization/FastArraySerializer.h"
#include "LimenChatHandler.generated.h"


class ULimenChatBox;
class ALimenChatHandler;

/** @brief Replicated chat message including its sender, content, timestamp, and identifier. */
USTRUCT(Blueprintable)
struct FChatMessage : public FFastArraySerializerItem
{
	GENERATED_BODY()

public:
	/** @brief Callback invoked when this message is added, changed, or removed by replication. */
	DECLARE_DELEGATE_OneParam(FReplicationEvent, const FFastArraySerializer& /* Serializer */ )

	/** @brief Creates an empty chat message. */
	FChatMessage() = default;
	/** @brief Creates a message and assigns its creation time and unique identifier.
	 * @param InSenderName Display name of the sender.
	 * @param InMessageContent Text sent in the message.
	 */
	explicit FChatMessage(const FString& InSenderName, const FString& InMessageContent)
	{
		SenderName = InSenderName;
		MessageContent = InMessageContent;
		Timestamp = FDateTime::Now();
		Id = FGuid::NewGuid();
	}

	/** @brief Invoked immediately before this item is removed by replication.
	 * @deprecated Use ALimenChatHandler::OnChatMessageRemoved.
	 */
	FReplicationEvent OnPreReplicatedRemove;
	/** @brief Invoked after this item is added by replication.
	 * @deprecated Use ALimenChatHandler::OnNewChatMessageReceived.
	 */
	FReplicationEvent OnPostReplicatedAdd;
	/** @brief Invoked after this item changes by replication.
	 * @deprecated Use ALimenChatHandler::OnChatMessageChanged.
	 */
	FReplicationEvent OnPostReplicatedChange;
	
	/** @brief Display name of the message sender. */
	UPROPERTY(BlueprintReadOnly)
	FString SenderName;

	/** @brief Text content of the chat message. */
	UPROPERTY(BlueprintReadOnly)
	FString MessageContent;
	
	/** @brief Local date and time when the message was created. */
	UPROPERTY(BlueprintReadOnly)
	FDateTime Timestamp;
	
	/** @brief Unique identifier assigned when the message is constructed. */
	UPROPERTY(BlueprintReadOnly)
	FGuid Id;

	/** @brief Notifies the bound callback before replicated removal.
	 * @param InArraySerializer Serializer containing the replicated array.
	 */
	void PreReplicatedRemove(const struct FFastArraySerializer& InArraySerializer)
	{
		const bool bResult = OnPreReplicatedRemove.ExecuteIfBound(InArraySerializer);
	}
	/** @brief Notifies the bound callback after replicated addition.
	 * @param InArraySerializer Serializer containing the replicated array.
	 */
	void PostReplicatedAdd(const FFastArraySerializer& InArraySerializer)
	{
		const bool bResult = OnPostReplicatedAdd.ExecuteIfBound(InArraySerializer);
	}
	/** @brief Notifies the bound callback after a replicated change.
	 * @param InArraySerializer Serializer containing the replicated array.
	 */
	void PostReplicatedChange(const FFastArraySerializer& InArraySerializer)
	{
		const bool bResult = OnPostReplicatedChange.ExecuteIfBound(InArraySerializer);
	}
};

/** @brief Fast-array serializer storing replicated chat messages. */
USTRUCT()
struct FMessageArrayContainer : public FFastArraySerializer
{
	GENERATED_BODY()
	
	/** @brief Replicated chat message items. */
	UPROPERTY()
	TArray<FChatMessage> Items;

	/** @brief Handler owning this container, used to raise notifications. Not replicated. */
	ALimenChatHandler* Owner = nullptr;

	/** @brief Ids of messages added by replication and not yet notified. Not replicated. */
	TArray<FGuid> PendingAddedIds;

	/** @brief Notifies the handler of messages about to be removed by replication.
	 * @param RemovedIndices Indices of the items being removed.
	 * @param FinalSize Item count after the update.
	 */
	void PreReplicatedRemove(const TArrayView<int32>& RemovedIndices, int32 FinalSize);
	/** @brief Records messages added by replication so OnRep can notify them.
	 * @param AddedIndices Indices of the added items.
	 * @param FinalSize Item count after the update.
	 */
	void PostReplicatedAdd(const TArrayView<int32>& AddedIndices, int32 FinalSize);
	/** @brief Notifies the handler of messages changed by replication.
	 * @param ChangedIndices Indices of the changed items.
	 * @param FinalSize Item count after the update.
	 */
	void PostReplicatedChange(const TArrayView<int32>& ChangedIndices, int32 FinalSize);

	/** @brief Serializes changes to the message list as a fast-array delta.
	 * @param DeltaParams Delta serialization state.
	 * @return True when serialization succeeds.
	 */
	bool NetDeltaSerialize(FNetDeltaSerializeInfo& DeltaParams)
	{
		return FFastArraySerializer::FastArrayDeltaSerialize<FChatMessage, FMessageArrayContainer>(Items, DeltaParams, *this);
	}
};

template<>
struct TStructOpsTypeTraits<FMessageArrayContainer> : public TStructOpsTypeTraitsBase2<FMessageArrayContainer>
{
	enum 
	{
		WithNetDeltaSerializer = true,
   };
};


/** @brief Multicast notification carrying a chat message. */
DECLARE_MULTICAST_DELEGATE_OneParam(FChatMessageDelegate, FChatMessage& /* Message */)

/** @brief Replicates chat messages and notifies listeners when new messages arrive. */
UCLASS()
class LIMENONLINECHAT_API ALimenChatHandler : public ALimenGameplayManager
{
	GENERATED_BODY()

	friend struct FChatMessage;

public:
	/** @brief Broadcast when a replicated chat message is received. */
	FChatMessageDelegate OnNewChatMessageReceived;
	/** @brief Broadcast with a copy of a message after replication changes it. Not raised on the authority. */
	FChatMessageDelegate OnChatMessageChanged;
	/** @brief Broadcast with a copy of a message before replication removes it. Not raised on the authority. */
	FChatMessageDelegate OnChatMessageRemoved;
	
	/** @brief Creates a chat handler actor. @param ObjectInitializer Object construction parameters. */
	explicit ALimenChatHandler(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
	/** @brief Links the replicated container back to this handler. */
	virtual void PostInitProperties() override;
	/** @brief Initializes chat handling when play begins. */
	virtual void BeginPlay() override;
	/** @brief Registers properties that replicate for this actor.
	 * @param OutLifetimeProps Receives replicated property lifetime settings.
	 */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** @brief Adds a message to the replicated chat history.
	 * @param InMessage Message to register.
	 */
	virtual void RegisterMessage(const FChatMessage& InMessage);
	/** @brief Gets the current chat history. @return Copy of the registered messages, oldest first. */
	TArray<FChatMessage> GetChatMessages() const;

protected:

private:
	/** @brief Replicated fast-array collection of chat messages. */
	UPROPERTY(ReplicatedUsing=OnRep_ChatMessages)
	FMessageArrayContainer ChatMessages;

	/** @brief Handles notification that the replicated chat history changed. */
	UFUNCTION()
	void OnRep_ChatMessages();
};
