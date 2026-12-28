// Copyright © 2024 FaceSoftware. All rights reserved.


#include "LimenOnlineChat/Public/Actors/LimenChatHandler.h"

#include "TimerManager.h"
#include "Net/UnrealNetwork.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetSystemLibrary.h"
#include "UMG/LimenChatBox.h"


ALimenChatHandler::ALimenChatHandler(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	bReplicates = true;
	bAlwaysRelevant = true;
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

/** @brief Returns a copy of the current chat history. */
TArray<FChatMessage> ALimenChatHandler::GetChatMessages() const
{
	return ChatMessages.Items;
}

/** @brief Sorts replicated history and notifies listeners of its latest message. */
void ALimenChatHandler::OnRep_ChatMessages()
{
	if (ChatMessages.Items.IsEmpty())
	{
		return;
	}

	ChatMessages.Items.Sort([](const FChatMessage& A, const FChatMessage& B)
	{
		return A.Timestamp < B.Timestamp;
	});
	
	OnNewChatMessageReceived.Broadcast(ChatMessages.Items.Last());
}
