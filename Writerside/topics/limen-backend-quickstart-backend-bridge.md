# Backend Bridge

## Prerequisites

- **Plugin:** `LimenOnline` enabled in your `.uproject` or `.uplugin`. It requires `LimenCore` and also enables `OnlineSubsystem`, `OnlineSubsystemUtils`, `OnlineSubsystemSteam`, and `SteamSockets`.
- **Module Dependency:** Add `"LimenBackend"` to your module's `.Build.cs`. The example below also needs `CoreUObject`, `Engine`, `HTTP`, and `Json`, which you must list yourself:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine" });
  PrivateDependencyModuleNames.AddRange(new string[] { "HTTP", "Json", "LimenBackend" });
  ```
- **Required Setup:** Enable the subsystem and add at least one backend definition, either in **Project Settings > Game > Limen Backend** or in `Config/DefaultLimen.ini`:
  ```ini
  [/Script/LimenBackend.LimenBackendDeveloperSettings]
  bUseBackendSubsystem=True
  +BackendInterfaces=(Id="DefaultBackend",Class="/Script/LimenBackend.LimenJsonBackendBridge",Config=(TargetAddress="127.0.0.1",TargetPort=8080,bUseSecureConnection=False,DefaultRequestTimeout=5.0,MaxPendingRequestsAllowed=10))
  ```

To use more endpoints, add one `+BackendInterfaces` line per backend, each with a unique `Id`:

```ini
+BackendInterfaces=(Id="Telemetry",Class="/Script/LimenBackend.LimenJsonBackendBridge",Config=(TargetAddress="telemetry.example.com",TargetPort=443,bUseSecureConnection=True))
```

Retrieve it with `Subsystem->GetInterface(TEXT("Telemetry"))`.

The settings class uses `Config=Limen` without `DefaultConfig`. After editing in Project Settings, check that the values you want to commit and package are in `Config/DefaultLimen.ini`.

 Config field | Default | Meaning |
 :--- | :--- | :--- |
 `TargetAddress` | `127.0.0.1` | Host name or IP address, without `http://` and without a trailing slash. |
 `TargetPort` | `80` | Omitted from the URL when it is the standard port for the scheme (80 for HTTP, 443 for HTTPS). |
 `bUseSecureConnection` | `false` | Use HTTPS. Set the port to `443` as well for a standard HTTPS server, because the port does not change automatically. |
 `GlobalHeaders` | `Content-Type` and `Accept` set to `application/json` | Sent with every request. |
 `DefaultRequestTimeout` | `5.0` | Seconds. |
 `MaxPendingRequestsAllowed` | `10` | Further requests are rejected while this many are in flight. |
 `EncryptionKey` | empty | Empty sends plain JSON. A non-empty key encrypts request bodies with AES-256, using at most 32 characters. See [Common Pitfalls](#common-pitfalls). |

## Minimal C++ Integration

The example is an actor that posts a score when it begins play. Replace `MYGAME_API` with your module's API macro.

### 1. Declare the Client

```cpp
// MyBackendClient.h
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MyBackendClient.generated.h"

UCLASS()
class MYGAME_API AMyBackendClient : public AActor
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;

private:
	void HandleScoreResponse(int32 ResponseCode, const FString& ResponseRawPayload);
};
```

### 2. Include the Required Headers

```cpp
// MyBackendClient.cpp
#include "MyBackendClient.h"

#include "Dom/JsonObject.h" // Must precede LimenBackendInterface.h
#include "Engine/GameInstance.h"
#include "Interfaces/IHttpResponse.h"
#include "Interfaces/LimenBackendInterface.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Subsystem/LimenBackendBridgeSubsystem.h"
```

### 3. Core Usage

```cpp
// MyBackendClient.cpp (continued)
void AMyBackendClient::BeginPlay()
{
	Super::BeginPlay();

	const UGameInstance* GameInstance = GetGameInstance();
	const ULimenBackendBridgeSubsystem* Subsystem =
		GameInstance ? GameInstance->GetSubsystem<ULimenBackendBridgeSubsystem>() : nullptr;
	if (!Subsystem)
	{
		UE_LOG(LogTemp, Warning, TEXT("Limen Backend subsystem is not enabled."));
		return;
	}

	ILimenBackendInterface* Backend = Subsystem->GetInterface(); // "DefaultBackend"
	if (!Backend)
	{
		UE_LOG(LogTemp, Warning, TEXT("No backend is registered as DefaultBackend."));
		return;
	}

	const TSharedRef<FJsonObject> Payload = MakeShared<FJsonObject>();
	Payload->SetStringField(TEXT("player"), TEXT("Ada"));
	Payload->SetNumberField(TEXT("score"), 1200);

	ILimenBackendInterface::FOnBackendResponse Callback;
	Callback.BindUObject(this, &AMyBackendClient::HandleScoreResponse);

	if (!Backend->SendRequest(ILimenBackendInterface::EHttpVerb::POST, TEXT("/api/scores"), Payload, Callback))
	{
		UE_LOG(LogTemp, Warning, TEXT("Score request was not started."));
	}
}

void AMyBackendClient::HandleScoreResponse(int32 ResponseCode, const FString& ResponseRawPayload)
{
	// 0 means a transport failure or timeout. 4xx and 5xx codes also arrive here.
	if (!EHttpResponseCodes::IsOk(ResponseCode))
	{
		UE_LOG(LogTemp, Warning, TEXT("Score request failed (%d): %s"), ResponseCode, *ResponseRawPayload);
		return;
	}

	TSharedPtr<FJsonObject> Json;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(ResponseRawPayload);
	if (FJsonSerializer::Deserialize(Reader, Json) && Json.IsValid())
	{
		UE_LOG(LogTemp, Log, TEXT("Score accepted."));
	}
}
```

To override the timeout for one call, pass it as the fifth argument:

```cpp
Backend->SendRequest(ILimenBackendInterface::EHttpVerb::GET, TEXT("/api/scores?top=10"), nullptr, Callback, 15.f);
```

### Alternative: Create a Bridge Without the Subsystem

You can own a `ULimenJsonBackendBridge` yourself. This is useful for tests, or when the endpoint is only known at runtime, because the subsystem creates its backends from project settings. Keep the bridge in a `UPROPERTY` so it is not garbage collected; a pending request does not keep it alive.

```cpp
// In the class declaration
UPROPERTY(Transient)
TObjectPtr<class ULimenJsonBackendBridge> Bridge;
```

```cpp
// In the .cpp file
#include "BackendBridges/LimenJsonBackendBridge.h"

Bridge = NewObject<ULimenJsonBackendBridge>(this);

FBackendConfig Config;
Config.TargetAddress = TEXT("api.example.com");
Config.TargetPort = 443;
Config.bUseSecureConnection = true;
Bridge->InitializeBackend(Config); // https://api.example.com
```

## Verification

1. Start an HTTP server on the configured address and port that handles `POST /api/scores`.
2. Play in editor with the actor placed in the level.
3. Check the Output Log:
    * At game instance startup, `LogLimen` reports `Backend initialized pointing to: http://127.0.0.1:8080` for the example backend, and one such line for each other definition.
    * With `log LogLimen Verbose`, it reports `Request sent to endpoint: /api/scores`.
    * On any HTTP response, it reports `Response received!`, then your callback runs.
    * With no server running, it reports `Network connection failed or timed out.` and your callback receives code `0`.

The module also includes automation tests. Run `Limen.Online.Backend` from the Session Frontend. They cover URL building, configuration updates, the capacity limit, separate subsystem instances, encryption key lengths, and real loopback HTTP. Separate `LimenPerformance.Online.Backend` and `LimenStress.Online.Backend` tests cover throughput, timeouts, and teardown.

## Common Pitfalls

* **`GetSubsystem` returns `nullptr`.** `bUseBackendSubsystem` is `false` by default, and the subsystem is also skipped when the definition list is empty.
* **`GetInterface()` returns `nullptr`.** The definition's `Id` must be `DefaultBackend`, or you must pass your ID to `GetInterface`.
* **Reusing an `Id`.** The later definition hides the earlier one without any warning. See [Initialization](limen-backend-system-backend-bridge.md#initialization).
* **Leaving `Class` empty.** The definition is not skipped, and startup fails.
* **Endpoint without a leading slash.** The URL and endpoint are concatenated directly, so `api/scores` produces a malformed URL.
* **Scheme in `TargetAddress`.** `https://api.example.com` produces `http://https://api.example.com`. Use the bare host and set `bUseSecureConnection`.
* **Treating `true` as success.** `SendRequest` returning `true` only means the request started. Check the response code in the callback.
* **Waiting for a callback after rejection.** When `SendRequest` returns `false`, do not expect the callback. Handle the failure at the call site.
* **Waiting for a callback after teardown.** Requests cancelled because the bridge is destroyed never call back.
* **Relying on `EncryptionKey` for security.** It only encrypts the request body, adds no authentication, and ignores characters after the 32nd. Responses are never decrypted. Use HTTPS. See [Request Body Encryption](limen-backend-system-backend-bridge.md#request-body-encryption).
* **Calling `ClearGlobalHeaders`.** It also removes `Content-Type` and `Accept`. Add them again if your server needs them.

## Next Steps

* [Architecture: Backend Bridge](limen-backend-system-backend-bridge.md)
* [`ULimenBackendBridgeSubsystem` API Reference](limen-backend-api-ulimen-backend-bridge-subsystem.md)
