// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/LimenMenuWidget.h"
#include "LimenChatBox.generated.h"

struct FChatMessage;
class ALimenChatHandler;
/** @brief Widget that displays chat messages received from a chat handler.
 * @warning Work in progress: this class may be broken and/or partially implemented.
 */
UCLASS()
class LIMENONLINECHAT_API ULimenChatBox : public ULimenMenuWidget
{
	GENERATED_BODY()

public:
	/** @brief Binds this widget to receive messages from a handler.
	 * @param Handler Chat handler to observe.
	 */
	void BindChatHandler(ALimenChatHandler* Handler);

protected:
	/** @brief Blueprint event raised when a new chat message is received.
	 * @param NewMessage Newly received message.
	 */
	UFUNCTION(BlueprintImplementableEvent)
	void MessageReceived(const FChatMessage& NewMessage);
};
