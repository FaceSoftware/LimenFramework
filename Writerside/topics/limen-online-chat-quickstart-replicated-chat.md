# Replicated Chat

## Prerequisites
- **Plugin:** `LimenOnline` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"LimenOnlineChat"` to `PublicDependencyModuleNames` (or `PrivateDependencyModuleNames`) in your target's `.Build.cs`. The example also needs `Engine` and `UMG`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "UMG", "LimenOnlineChat" });
  ```
- **Required Setup:** No Gameplay Tags, Data Assets, or INI entries are needed. You do not need to set `ChatEncryptionKey`.

## Minimal C++ Integration

The example uses these pieces:

* The **Game Mode** spawns the chat handler on the server.
* The **Game State** replicates a reference to it, so clients can find it.
* The **Player Controller** creates the chat widget and sends messages through a Server RPC.

Add your module's `API` macro to the classes if other modules need them.

### 1. Include the Required Headers
```cpp
#include "Actors/LimenChatHandler.h"   // ALimenChatHandler, FChatMessage
#include "UMG/LimenChatBox.h"          // ULimenChatBox
```

### 2. Core Usage

#### Game State

```cpp
// MyChatGameState.h
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "MyChatGameState.generated.h"

class ALimenChatHandler;

UCLASS()
class AMyChatGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(Replicated)
	TObjectPtr<ALimenChatHandler> ChatHandler;
};
```

```cpp
// MyChatGameState.cpp
#include "MyChatGameState.h"

#include "Actors/LimenChatHandler.h"
#include "Net/UnrealNetwork.h"

void AMyChatGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AMyChatGameState, ChatHandler);
}
```

#### Game Mode

```cpp
// MyChatGameMode.h
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "MyChatGameMode.generated.h"

UCLASS()
class AMyChatGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AMyChatGameMode();

	virtual void InitGameState() override;
};
```

```cpp
// MyChatGameMode.cpp
#include "MyChatGameMode.h"

#include "Actors/LimenChatHandler.h"
#include "Engine/World.h"
#include "MyChatGameState.h"
#include "MyChatPlayerController.h"

AMyChatGameMode::AMyChatGameMode()
{
	GameStateClass = AMyChatGameState::StaticClass();
	PlayerControllerClass = AMyChatPlayerController::StaticClass();
}

void AMyChatGameMode::InitGameState()
{
	Super::InitGameState();

	if (AMyChatGameState* ChatState = GetGameState<AMyChatGameState>())
	{
		ChatState->ChatHandler = GetWorld()->SpawnActor<ALimenChatHandler>();
	}
}
```

#### Player Controller

```cpp
// MyChatPlayerController.h
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "MyChatPlayerController.generated.h"

class ALimenChatHandler;
class ULimenChatBox;

UCLASS()
class AMyChatPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION(Server, Reliable, BlueprintCallable, Category = "Chat")
	void ServerSendChatMessage(const FString& Content);

	/** Widget Blueprint whose parent class is LimenChatBox. */
	UPROPERTY(EditDefaultsOnly, Category = "Chat")
	TSubclassOf<ULimenChatBox> ChatBoxClass;

private:
	void TryBindChatBox();
	ALimenChatHandler* FindChatHandler() const;

	UPROPERTY()
	TObjectPtr<ULimenChatBox> ChatBox;
};
```

```cpp
// MyChatPlayerController.cpp
#include "MyChatPlayerController.h"

#include "Actors/LimenChatHandler.h"
#include "Blueprint/UserWidget.h"
#include "Engine/World.h"
#include "GameFramework/PlayerState.h"
#include "MyChatGameState.h"
#include "TimerManager.h"
#include "UMG/LimenChatBox.h"

void AMyChatPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (IsLocalController() && ChatBoxClass)
	{
		TryBindChatBox();
	}
}

void AMyChatPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (ChatBox)
	{
		if (ALimenChatHandler* Handler = FindChatHandler())
		{
			Handler->OnNewChatMessageReceived.RemoveAll(ChatBox.Get());
		}
		ChatBox->RemoveFromParent();
	}

	Super::EndPlay(EndPlayReason);
}

ALimenChatHandler* AMyChatPlayerController::FindChatHandler() const
{
	const AMyChatGameState* ChatState = GetWorld()->GetGameState<AMyChatGameState>();
	return ChatState ? ChatState->ChatHandler.Get() : nullptr;
}

void AMyChatPlayerController::TryBindChatBox()
{
	ALimenChatHandler* Handler = FindChatHandler();
	if (!Handler)
	{
		// On clients the Game State or the handler may not have replicated yet.
		GetWorldTimerManager().SetTimerForNextTick(this, &AMyChatPlayerController::TryBindChatBox);
		return;
	}

	ChatBox = CreateWidget<ULimenChatBox>(this, ChatBoxClass);
	if (ChatBox)
	{
		ChatBox->AddToViewport();
		ChatBox->BindChatHandler(Handler);
	}
}

void AMyChatPlayerController::ServerSendChatMessage_Implementation(const FString& Content)
{
	ALimenChatHandler* Handler = FindChatHandler();
	const FString Text = Content.TrimStartAndEnd().Left(256);
	if (!Handler || !PlayerState || Text.IsEmpty())
	{
		return;
	}

	// The sender name comes from the server, never from the client.
	Handler->RegisterMessage(FChatMessage(PlayerState->GetPlayerName(), Text));
}
```

The 256-character limit is an example. The module does not impose one.

`BindChatHandler` is plain C++, not a `UFUNCTION`, so Blueprint cannot call it. It first replays the existing history through **Message Received**, then forwards new messages.

### 3. Create the Chat Widget

<warning>
<p>The source marks <code>ULimenChatBox</code> as work in progress: it "may be broken and/or partially implemented". Test the widget in your project before you rely on it.</p>
</warning>

1. Create a Widget Blueprint with `LimenChatBox` as its parent class.
2. Implement the **Message Received** event. Add a row that shows the message's sender name and content.
3. From your text input, call **Server Send Chat Message** on the owning Player Controller.
4. Create a Blueprint subclass of `AMyChatPlayerController` and set **Chat Box Class** to your widget. Create a Blueprint subclass of `AMyChatGameMode`, set its Player Controller Class to that controller Blueprint, and use this Game Mode in your map.

<!-- TODO: verify that FChatMessage members can be read in a Widget Blueprint. The struct is declared USTRUCT(Blueprintable), not BlueprintType. -->
<!-- TODO: verify whether the ULimenMenuWidget base class (LimenWidgets) requires extra setup, such as visibility or input handling. -->

### Optional: Listen From C++

The delegate passes a non-const reference. A member function bound with `AddUObject` must take `FChatMessage&`, not `const FChatMessage&`.

```cpp
// Declared in your UObject-derived class:
void HandleChatMessage(FChatMessage& Message);

// Bind once, after you have the handler:
Handler->OnNewChatMessageReceived.AddUObject(this, &ThisClass::HandleChatMessage);

// Unbind when the listener shuts down:
Handler->OnNewChatMessageReceived.RemoveAll(this);
```

This only reports messages that arrive after you bind. Read `Handler->GetChatMessages()` for the earlier ones.

On clients, `OnChatMessageChanged` and `OnChatMessageRemoved` use the same signature. The module has no public function that edits or removes messages, so a normal setup never raises them.

## Verification

1. In the editor, set **Number of Players** to `2` and **Net Mode** to **Play As Listen Server**.
2. Send a message from each window. Both chat boxes should show both messages once.
3. Send several messages in one server frame. The client's chat box should show each of them once.
4. On the client, inspect `Timestamp` in `GetChatMessages()` and check that it matches the server value.

The module writes no log output, so use the widget, a breakpoint, or your own log in a listener.

To check storage and the notification logic without a network, run the automation tests in the `Limen.Online.Chat` group from the Session Frontend.

## Common Pitfalls

* **Calling `RegisterMessage` on a client.** Nothing reaches the server. Use a Server RPC on an actor that the client owns, such as the Player Controller.
* **Declaring the Server RPC on the chat handler.** Clients do not own the handler, so such an RPC is dropped.
* **Binding before the handler has replicated.** `BindChatHandler` silently does nothing when the handler is not valid. Retry until you have it, as the example does. The retry never ends if the map does not use the chat Game Mode and Game State.
* **Calling `BindChatHandler` again on the same widget.** The binding is replaced, but the whole history is replayed, so existing rows appear twice unless you clear your list first.
* **Switching to another handler.** `BindChatHandler` does not unbind from the old one. Call `OldHandler->OnNewChatMessageReceived.RemoveAll(ChatBox)` first.
* **Clearing the delegate.** `OnNewChatMessageReceived.Clear()` removes every listener, not only yours. Use `RemoveAll` with your object.
* **Assuming live rows are always sorted.** Messages are sorted within one replication update. If exact order matters, rebuild the list from `GetChatMessages()`.
* **Replying from inside a listener.** On the server or host, calling `RegisterMessage` during the broadcast can invalidate the message reference. Delay the reply to the next tick.
* **Seamless travel.** The example does not carry the handler or its history to the next map.

## Next Steps
* [Architecture: Replicated Chat](limen-online-chat-system-replicated-chat.md)
* [`ALimenChatHandler` API Reference](limen-online-chat-api-a-limen-chat-handler.md)
