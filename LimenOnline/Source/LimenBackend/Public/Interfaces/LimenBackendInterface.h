// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "LimenBackendInterface.generated.h"

struct FBackendConfig;


// This class does not need to be modified.
UINTERFACE()
class ULimenBackendInterface : public UInterface
{
	GENERATED_BODY()
};


/**
 * 
 */
class LIMENBACKEND_API ILimenBackendInterface
{
	GENERATED_BODY()

	// Add interface functions to this class. This is the class that will be inherited to implement this interface.
public:
	DECLARE_DELEGATE_TwoParams(FOnBackendResponse, int32 /* ResponseCode */, const FString& /* ResponseRawPayload */);
	
	enum class EHttpVerb : uint8
	{
		GET		= 0x0,
		POST	= 0x1,
		PUT		= 0x2,
		DEL		= 0x4,
	};
	
#pragma region Configuration
	
	virtual void InitializeBackend(const FBackendConfig& Config) = 0;
	
	virtual void SetEncryptionKey(const FString& InKey) = 0;
	virtual void SetTargetAddress(const FString& InIPOrDomain) = 0;
	virtual void SetTargetPort(int32 InPort) = 0;
	virtual void SetUseSecureConnection(bool bUseSSL) = 0;
	virtual void SetGlobalHeader(const FString& HeaderName, const FString& HeaderValue) = 0;
	virtual void ClearGlobalHeaders() = 0;
	virtual void SetRequestTimeout(float InTimeout) = 0;
	
	virtual FString GetEncryptionKey() const = 0;
	virtual FString GetTargetAddress() const = 0;
	virtual int32 GetTargetPort() const = 0;
	virtual bool IsUsingSecureConnection() const = 0;
	virtual void GetGlobalHeader(FString& OutHeaderName, FString& OutHeaderValue) const = 0;
	virtual void GetRequestTimeout() const = 0;
	
#pragma endregion
	
	
#pragma region Requests
	
	virtual bool SendRequest(EHttpVerb Verb, const FString& Endpoint, TSharedPtr<FJsonObject> Payload, const FOnBackendResponse& Callback, float CustomTimeout = 0.f) = 0;
	
#pragma endregion
};
