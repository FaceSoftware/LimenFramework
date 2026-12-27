// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Developer/LimenBackendDeveloperSettings.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/LimenBackendInterface.h"
#include "UObject/Object.h"
#include "LimenJsonBackendBridge.generated.h"


/**
 * @brief Implements JSON HTTP requests for a configurable backend endpoint.
 * @warning This class is a WIP and may be broken and/or partially implemented.
 */
UCLASS()
class LIMENBACKEND_API ULimenJsonBackendBridge : public UObject, public ILimenBackendInterface
{
	GENERATED_BODY()
	
public:
	/** @brief Creates a backend bridge with default configuration. */
	ULimenJsonBackendBridge();
	/** @brief Cancels outstanding HTTP requests before the object is destroyed. */
	virtual void BeginDestroy() override;
	
#pragma region Configuration
	
	/** @brief Replaces the active backend configuration.
	 * @param Config Configuration to use for subsequent requests.
	 */
	virtual void InitializeBackend(const FBackendConfig& Config) override;
	
	/** @brief Sets the key used to encrypt request payloads.
	 * @param InKey Encryption key.
	 */
	virtual void SetEncryptionKey(const FString& InKey) override;
	/** @brief Sets the backend host name or IP address.
	 * @param InIPOrDomain Host name or IP address.
	 */
	virtual void SetTargetAddress(const FString& InIPOrDomain) override;
	/** @brief Sets the backend port.
	 * @param InPort Port number.
	 */
	virtual void SetTargetPort(int32 InPort) override;
	/** @brief Enables or disables HTTPS for requests.
	 * @param bUseSSL Whether to use a secure connection.
	 */
	virtual void SetUseSecureConnection(bool bUseSSL) override;
	/** @brief Adds or updates a default request header.
	 * @param HeaderName Header key.
	 * @param HeaderValue Header value; an empty value removes the header.
	 */
	virtual void SetGlobalHeader(const FString& HeaderName, const FString& HeaderValue) override;
	/** @brief Sets the default timeout for backend requests.
	 * @param InTimeout Timeout in seconds.
	 */
	virtual void SetRequestTimeout(float InTimeout) override;
	/** @brief Removes all default request headers. */
	virtual void ClearGlobalHeaders() override;
	
	/** @brief Gets the configured encryption key. @return The encryption key. */
	virtual FString GetEncryptionKey() const override;
	/** @brief Gets the configured backend host.
	 * @return The host name or IP address.
	 */
	virtual FString GetTargetAddress() const override;
	/** @brief Gets the configured backend port. @return The port number. */
	virtual int32 GetTargetPort() const override;
	/** @brief Checks whether HTTPS is configured.
	 * @return True when secure connections are enabled.
	 */
	virtual bool IsUsingSecureConnection() const override;
	/** @brief Looks up a default request header by name.
	 * @param HeaderName Header key to look up.
	 * @param OutHeaderValue Receives the header value; emptied when the header is not configured.
	 * @return True when the header is configured.
	 */
	virtual bool GetGlobalHeader(const FString& HeaderName, FString& OutHeaderValue) const override;
	/** @brief Gets the configured default request timeout. @return Timeout in seconds. */
	virtual float GetRequestTimeout() const override;
	
#pragma endregion
	
	
#pragma region Requests
	
	/** @brief Sends a JSON request to a backend endpoint.
	 * @param Verb HTTP method to use.
	 * @param Endpoint Relative endpoint path.
	 * @param Payload JSON request body.
	 * @param Callback Called with the response code and raw response body.
	 * @param CustomTimeout Optional timeout override in seconds; zero uses the configured default.
	 * @return True if the request was accepted for processing.
	 */
	virtual bool SendRequest(EHttpVerb Verb, const FString& Endpoint, TSharedPtr<FJsonObject> Payload, const FOnBackendResponse& Callback, float CustomTimeout = 0.f) override;
	
#pragma endregion
	
protected:
	
private:
	/** @brief Encrypts a string using the bridge's configured encryption format.
	 * @param InString Plain text to encrypt.
	 * @param InKey Encryption key.
	 * @return Encrypted string.
	 */
	static FString Encrypt(const FString& InString, const FString& InKey);

	/** @brief Configuration currently applied to this bridge. */
	FBackendConfig CurrentConfig;
	/** @brief HTTP requests currently awaiting completion. */
	TSet<FHttpRequestPtr> PendingRequests;

	/** @brief Handles an HTTP completion and forwards its result to the client.
	 * @param Request Completed request.
	 * @param Response HTTP response, if one was received.
	 * @param bWasSuccessful Whether the transport completed successfully.
	 * @param ClientCallback Callback supplied by the request caller.
	 */
	void OnHttpResponseReceived(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bWasSuccessful, FOnBackendResponse ClientCallback);
};
