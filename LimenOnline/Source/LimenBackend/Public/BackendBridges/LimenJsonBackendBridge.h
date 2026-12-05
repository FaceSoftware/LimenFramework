// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Developer/LimenBackendDeveloperSettings.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/LimenBackendInterface.h"
#include "UObject/Object.h"
#include "LimenJsonBackendBridge.generated.h"


/**
 * 
 */
UCLASS()
class LIMENBACKEND_API ULimenJsonBackendBridge : public UObject, public ILimenBackendInterface
{
	GENERATED_BODY()
	
public:
	ULimenJsonBackendBridge();
	virtual void BeginDestroy() override;
	
#pragma region Configuration
	
	virtual void InitializeBackend(const FBackendConfig& Config) override;
	
	virtual void SetEncryptionKey(const FString& InKey) override;
	virtual void SetTargetAddress(const FString& InIPOrDomain) override;
	virtual void SetTargetPort(int32 InPort) override;
	virtual void SetUseSecureConnection(bool bUseSSL) override;
	virtual void SetGlobalHeader(const FString& HeaderName, const FString& HeaderValue) override;
	virtual void SetRequestTimeout(float InTimeout) override;
	virtual void ClearGlobalHeaders() override;
	
	virtual FString GetEncryptionKey() const override;
	virtual FString GetTargetAddress() const override;
	virtual int32 GetTargetPort() const override;
	virtual bool IsUsingSecureConnection() const override;
	virtual void GetGlobalHeader(FString& OutHeaderName, FString& OutHeaderValue) const override;
	virtual void GetRequestTimeout() const override;
	
#pragma endregion
	
	
#pragma region Requests
	
	virtual bool SendRequest(EHttpVerb Verb, const FString& Endpoint, TSharedPtr<FJsonObject> Payload, const FOnBackendResponse& Callback, float CustomTimeout = 0.f) override;
	
#pragma endregion
	
protected:
	
private:
	static FString Encrypt(const FString& InString, const FString& InKey);
	
	FBackendConfig CurrentConfig;
	TSet<FHttpRequestPtr> PendingRequests;
	
	void OnHttpResponseReceived(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bWasSuccessful, FOnBackendResponse ClientCallback);
};
