// Copyright © 2024 FaceSoftware. All rights reserved.


#include "LimenOnlineChat/Public/Actors/LimenChatHandler.h"

#include "Algo/Reverse.h"
#include "TimerManager.h"
#include "Net/UnrealNetwork.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetSystemLibrary.h"
#include "UMG/LimenChatBox.h"


namespace
{
	void SortChatMessagesByTimestamp(TArray<FChatMessage>& Messages)
	{
		Messages.StableSort([](const FChatMessage& A, const FChatMessage& B)
		{
			return A.Timestamp < B.Timestamp;
		});
	}
}

void FMessageArrayContainer::PreReplicatedRemove(const TArrayView<int32>& RemovedIndices, int32 FinalSize)
{
	if (!Owner)
	{
		return;
	}

	for (const int32 Index : RemovedIndices)
	{
		FChatMessage Message = Items[Index];
		Owner->OnChatMessageRemoved.Broadcast(Message);
	}
}

void FMessageArrayContainer::PostReplicatedAdd(const TArrayView<int32>& AddedIndices, int32 FinalSize)
{
	for (const int32 Index : AddedIndices)
	{
		PendingAddedIds.Add(Items[Index].Id);
	}
}

void FMessageArrayContainer::PostReplicatedChange(const TArrayView<int32>& ChangedIndices, int32 FinalSize)
{
	if (!Owner)
	{
		return;
	}

	for (const int32 Index : ChangedIndices)
	{
		FChatMessage Message = Items[Index];
		Owner->OnChatMessageChanged.Broadcast(Message);
	}
}


ALimenChatHandler::ALimenChatHandler(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	bReplicates = true;
	bAlwaysRelevant = true;
}

void ALimenChatHandler::PostInitProperties()
{
	Super::PostInitProperties();

	// Assigned after property initialization, which may copy the container from an archetype.
	ChatMessages.Owner = this;
}

void ALimenChatHandler::BeginPlay()
{
	Super::BeginPlay();
}

void ALimenChatHandler::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	DOREPLIFETIME(ALimenChatHandler, ChatMessages);
}

/** @brief Adds a message to replicated history and notifies local listeners. */
void ALimenChatHandler::RegisterMessage(const FChatMessage& InMessage)
{
	ChatMessages.Items.Push(InMessage);
	ChatMessages.MarkItemDirty(ChatMessages.Items.Last());

	if (GetNetMode() != NM_Client)
	{
		OnNewChatMessageReceived.Broadcast(ChatMessages.Items.Last());
	}
}

/** @brief Returns a copy of the current chat history, oldest first. */
TArray<FChatMessage> ALimenChatHandler::GetChatMessages() const
{
	TArray<FChatMessage> Messages = ChatMessages.Items;
	SortChatMessagesByTimestamp(Messages);
	return Messages;
}

/** @brief Notifies listeners of each message added by replication, oldest first. */
void ALimenChatHandler::OnRep_ChatMessages()
{
	// Counted so that messages sharing an Id are still notified once per addition.
	TMap<FGuid, int32> PendingCounts;
	for (const FGuid& Id : ChatMessages.PendingAddedIds)
	{
		++PendingCounts.FindOrAdd(Id);
	}
	ChatMessages.PendingAddedIds.Reset();

	// Copies stay valid if a listener appends a message.
	TArray<FChatMessage> AddedMessages;
	for (int32 Index = ChatMessages.Items.Num() - 1; Index >= 0; --Index)
	{
		int32* Remaining = PendingCounts.Find(ChatMessages.Items[Index].Id);
		if (Remaining && *Remaining > 0)
		{
			--*Remaining;
			AddedMessages.Add(ChatMessages.Items[Index]);
		}
	}
	Algo::Reverse(AddedMessages);
	SortChatMessagesByTimestamp(AddedMessages);

	for (FChatMessage& Message : AddedMessages)
	{
		OnNewChatMessageReceived.Broadcast(Message);
	}
}
