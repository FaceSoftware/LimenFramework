// Fill out your copyright notice in the Description page of Project Settings.


#include "BackendBridges/LimenJsonBackendBridge.h"

#include "HttpModule.h"
#include "Interfaces/IHttpResponse.h"
#include "LogMacros/LimenLogMacros.h"


ULimenJsonBackendBridge::ULimenJsonBackendBridge()
{
}

void ULimenJsonBackendBridge::BeginDestroy()
{
	TSet<FHttpRequestPtr> Requests = MoveTemp(PendingRequests);
	PendingRequests.Reset();
	for (const FHttpRequestPtr& Request : Requests)
	{
		Request->OnProcessRequestComplete().Unbind();
		Request->CancelRequest();
	}
	Super::BeginDestroy();
}

void ULimenJsonBackendBridge::InitializeBackend(const FBackendConfig& Config)
{
	CurrentConfig = Config;
	
	LIMEN_LOG(LogLimen, Log, this, TEXT("Backend initialized pointing to: %s"), *CurrentConfig.GetURL())
}

void ULimenJsonBackendBridge::SetEncryptionKey(const FString& InKey)
{
	CurrentConfig.EncryptionKey = InKey;
}

void ULimenJsonBackendBridge::SetTargetAddress(const FString& InIPOrDomain)
{
	CurrentConfig.TargetAddress = InIPOrDomain;
}

void ULimenJsonBackendBridge::SetTargetPort(int32 InPort)
{
	CurrentConfig.TargetPort = InPort;
}

void ULimenJsonBackendBridge::SetUseSecureConnection(bool bUseSSL)
{
	CurrentConfig.bUseSecureConnection = bUseSSL;
}

void ULimenJsonBackendBridge::SetGlobalHeader(const FString& HeaderName, const FString& HeaderValue)
{
	if (HeaderValue.IsEmpty())
	{
		CurrentConfig.GlobalHeaders.Remove(HeaderName);
	}
	else
	{
		CurrentConfig.GlobalHeaders.Add(HeaderName, HeaderValue);
	}
}

void ULimenJsonBackendBridge::SetRequestTimeout(float InTimeout)
{
	CurrentConfig.DefaultRequestTimeout = InTimeout;
}

void ULimenJsonBackendBridge::ClearGlobalHeaders()
{
	CurrentConfig.GlobalHeaders.Empty();
}

FString ULimenJsonBackendBridge::GetEncryptionKey() const
{
	return CurrentConfig.EncryptionKey;
}

FString ULimenJsonBackendBridge::GetTargetAddress() const
{
	return CurrentConfig.TargetAddress;
}

int32 ULimenJsonBackendBridge::GetTargetPort() const
{
	return CurrentConfig.TargetPort;
}

bool ULimenJsonBackendBridge::IsUsingSecureConnection() const
{
	return CurrentConfig.bUseSecureConnection;
}

bool ULimenJsonBackendBridge::GetGlobalHeader(const FString& HeaderName, FString& OutHeaderValue) const
{
	if (const FString* HeaderValue = CurrentConfig.GlobalHeaders.Find(HeaderName))
	{
		OutHeaderValue = *HeaderValue;
		return true;
	}
	
	OutHeaderValue.Reset();
	return false;
}

float ULimenJsonBackendBridge::GetRequestTimeout() const
{
	return CurrentConfig.DefaultRequestTimeout;
}

bool ULimenJsonBackendBridge::SendRequest(EHttpVerb Verb, const FString& Endpoint, const TSharedPtr<FJsonObject> Payload,
	const FOnBackendResponse& Callback, const float CustomTimeout)
{
	if (HasAnyFlags(RF_BeginDestroyed | RF_FinishDestroyed) || PendingRequests.Num() >= CurrentConfig.MaxPendingRequestsAllowed)
	{
		return false;
	}
	
	
	// 1. Create a fresh instance of a native Unreal HTTP Request
	TSharedRef<IHttpRequest> HttpRequest = FHttpModule::Get().CreateRequest();
	
	const FString VerbString = [Verb]
	{
		switch (Verb)
		{
		case EHttpVerb::GET:  return TEXT("GET");
		case EHttpVerb::POST: return TEXT("POST");
		case EHttpVerb::PUT:  return TEXT("PUT");
		case EHttpVerb::DEL:  return TEXT("DELETE");
		default:			  checkNoEntry() return TEXT("INVALID");
		}
	}();
    
	// 2. Set the destination URL by combining our config base URL with the requested route endpoint
	HttpRequest->SetURL(CurrentConfig.GetURL() + Endpoint);
	HttpRequest->SetVerb(VerbString);
	HttpRequest->SetTimeout(CustomTimeout <= 0.f ? CurrentConfig.DefaultRequestTimeout : CustomTimeout);

	// 3. Set standard and custom global headers    
	for (const auto& HeaderPair : CurrentConfig.GlobalHeaders)
	{
		HttpRequest->SetHeader(HeaderPair.Key, HeaderPair.Value);
	}

	// 4. Serialize our incoming FJsonObject structural payload into a flat text string
	if (Payload.IsValid())
	{
		FString JsonString;
		TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&JsonString);
		if (FJsonSerializer::Serialize(Payload.ToSharedRef(), Writer))
		{
			HttpRequest->SetContentAsString(Encrypt(JsonString, CurrentConfig.EncryptionKey));
		}
	}

	// 5. Bind our internal response handler, passing along the game client's original callback delegate
	HttpRequest->OnProcessRequestComplete().BindUObject(this, &ULimenJsonBackendBridge::OnHttpResponseReceived, Callback);

	// 6. Process asynchronously!
	PendingRequests.Add(HttpRequest);
	if (!HttpRequest->ProcessRequest())
	{
		PendingRequests.Remove(HttpRequest);
		HttpRequest->OnProcessRequestComplete().Unbind();
		return false;
	}
	
	LIMEN_LOG(LogLimen, Verbose, this, TEXT("Request sent to endpoint: %s"), *Endpoint);
	
	return true;
}

FString ULimenJsonBackendBridge::Encrypt(const FString& InString, const FString& InKey)
{
	if (InString.IsEmpty()) { return TEXT(""); }
	if (InKey.IsEmpty()) { return InString; }

	// 1. Prepare a standard 32-byte key buffer for AES-256
	ANSICHAR KeyBytes[33]; // One extra byte for the string terminator
	FMemory::Memzero(KeyBytes, sizeof(KeyBytes)); // Zero out buffer first
    
	// Copy up to 32 characters of the provided key safely
	int32 CharsToCopy = FMath::Min(InKey.Len(), 32);
	FCStringAnsi::Strncpy(KeyBytes, TCHAR_TO_ANSI(*InKey), CharsToCopy + 1);
	
	// Hand AES exactly 32 bytes; the string overload asserts on shorter keys
	FAES::FAESKey AesKey;
	FMemory::Memcpy(AesKey.Key, KeyBytes, sizeof(AesKey.Key));

	// 2. Convert the input source string into a raw UTF-8 byte array
	FTCHARToUTF8 UTF8Data(*InString);
	TArray<uint8> RawData;
	RawData.Append((uint8*)UTF8Data.Get(), UTF8Data.Length());

	// 3. AES requires data sizes aligned perfectly to 16-byte blocks.
	// Calculate required padded size and fill empty trailing bytes with zeros.
	const int32 Alignment = 16;
	const int32 PaddedSize = ((RawData.Num() + Alignment - 1) / Alignment) * Alignment;
	while (RawData.Num() < PaddedSize)
	{
		RawData.Add(0); 
	}

	// 4. Execute native hardware-accelerated encryption directly on the block memory allocations
	FAES::EncryptData(RawData.GetData(), RawData.Num(), AesKey);

	// 5. Convert the encrypted binary blob to a Base64 string so it doesn't break web routes
	const FString EncryptedBase64 = FBase64::Encode(RawData);

	// 6. Wrap it in a clean, standardized JSON format that the backend expects
	TSharedPtr<FJsonObject> EncryptedWrapper = MakeShareable(new FJsonObject());
	EncryptedWrapper->SetStringField(TEXT("ciphertext"), EncryptedBase64);

	FString FinalJsonString;
	TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&FinalJsonString);
	if (FJsonSerializer::Serialize(EncryptedWrapper.ToSharedRef(), Writer))
	{
		return FinalJsonString;
	}

	return TEXT("");
}

void ULimenJsonBackendBridge::OnHttpResponseReceived(FHttpRequestPtr Request, FHttpResponsePtr Response,
                                                     bool bWasSuccessful, FOnBackendResponse ClientCallback)
{
	// 1. Instantly remove from tracking so memory can clean up naturally
	if (!Request.IsValid() || PendingRequests.Remove(Request) == 0)
	{
		return;
	}
	Request->OnProcessRequestComplete().Unbind();

	// 2. Safe check: If the connection dropped entirely, handle it cleanly without crashing
	if (!bWasSuccessful || !Response.IsValid())
	{
		LIMEN_LOG(LogLimen, Error, this, TEXT("Network connection failed or timed out."));
		ClientCallback.ExecuteIfBound(0, TEXT("{\"error\": \"Network failure\"}"));
		return;
	}
	
	
	LIMEN_LOG(LogLimen, Log, this, TEXT("Response received!"));
	
	// 4. Safely forward the execution data back to your UI or gameplay systems
	ClientCallback.ExecuteIfBound(Response->GetResponseCode(), Response->GetContentAsString());
}
