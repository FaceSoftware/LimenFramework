// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "LimenBackendInterface.generated.h"

struct FBackendConfig;


/** @brief Unreal reflection wrapper for the backend implementation interface. */
UINTERFACE()
class ULimenBackendInterface : public UInterface
{
	GENERATED_BODY()
};


/** @brief Contract for initializing and issuing requests to a backend service. */
class LIMENBACKEND_API ILimenBackendInterface
{
	GENERATED_BODY()

	// Add interface functions to this class. This is the class that will be inherited to implement this interface.
public:
	/** @brief Callback carrying an HTTP response code and its unprocessed body. */
	DECLARE_DELEGATE_TwoParams(FOnBackendResponse, int32 /* ResponseCode */, const FString& /* ResponseRawPayload */);
	
	/** @brief HTTP methods supported by backend requests. */
	enum class EHttpVerb : uint8
	{
		/** Retrieve a resource without submitting a request body. */
		GET		= 0x0,
		/** Submit a resource for creation or processing. */
		POST	= 0x1,
		/** Replace or update a resource. */
		PUT		= 0x2,
		/** Delete a resource. */
		DEL		= 0x4,
	};
	
#pragma region Configuration
	
	/** @brief Initializes the implementation from a complete configuration.
	 * @param Config Backend configuration to apply.
	 */
	virtual void InitializeBackend(const FBackendConfig& Config) = 0;
	
	/** @brief Sets the payload encryption key. @param InKey Key to use. */
	virtual void SetEncryptionKey(const FString& InKey) = 0;
	/** @brief Sets the backend host. @param InIPOrDomain Host name or IP address. */
	virtual void SetTargetAddress(const FString& InIPOrDomain) = 0;
	/** @brief Sets the backend port. @param InPort Port number. */
	virtual void SetTargetPort(int32 InPort) = 0;
	/** @brief Selects whether requests use HTTPS. @param bUseSSL True to enable HTTPS. */
	virtual void SetUseSecureConnection(bool bUseSSL) = 0;
	/** @brief Adds, updates, or removes a default request header.
	 * @param HeaderName Header key.
	 * @param HeaderValue Header value; an empty value may remove it.
	 */
	virtual void SetGlobalHeader(const FString& HeaderName, const FString& HeaderValue) = 0;
	/** @brief Removes all default request headers. */
	virtual void ClearGlobalHeaders() = 0;
	/** @brief Sets the default request timeout. @param InTimeout Timeout in seconds. */
	virtual void SetRequestTimeout(float InTimeout) = 0;

	/** @brief Gets the encryption key. @return Configured key. */
	virtual FString GetEncryptionKey() const = 0;
	/** @brief Gets the backend host. @return Host name or IP address. */
	virtual FString GetTargetAddress() const = 0;
	/** @brief Gets the backend port. @return Configured port. */
	virtual int32 GetTargetPort() const = 0;
	/** @brief Checks whether HTTPS is enabled. @return True if secure connections are enabled. */
	virtual bool IsUsingSecureConnection() const = 0;
	/** @brief Looks up a default request header by name.
	 * @param HeaderName Header key to look up.
	 * @param OutHeaderValue Receives the header value; emptied when the header is not configured.
	 * @return True when the header is configured.
	 */
	virtual bool GetGlobalHeader(const FString& HeaderName, FString& OutHeaderValue) const = 0;
	/** @brief Gets the configured default request timeout. @return Timeout in seconds. */
	virtual float GetRequestTimeout() const = 0;
	
#pragma endregion
	
	
#pragma region Requests
	
	/** @brief Submits a request to the configured backend.
	 * @param Verb HTTP method.
	 * @param Endpoint Relative endpoint path.
	 * @param Payload JSON request body.
	 * @param Callback Receives response code and raw body.
	 * @param CustomTimeout Optional timeout override in seconds; zero selects the default.
	 * @return True if accepted for processing.
	 */
	virtual bool SendRequest(EHttpVerb Verb, const FString& Endpoint, TSharedPtr<FJsonObject> Payload, const FOnBackendResponse& Callback, float CustomTimeout = 0.f) = 0;
	
#pragma endregion
};
