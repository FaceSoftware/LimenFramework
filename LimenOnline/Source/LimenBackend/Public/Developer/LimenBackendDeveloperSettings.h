// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "LimenBackendDeveloperSettings.generated.h"


/** @brief Runtime settings used to configure requests to a backend service. */
USTRUCT()
struct FBackendConfig
{
	GENERATED_BODY()
	
	/** @brief Initializes the standard JSON content and accept headers. */
	FBackendConfig()
	{
		GlobalHeaders.Add(TEXT("Content-Type"), TEXT("application/json"));
		GlobalHeaders.Add(TEXT("Accept"), TEXT("application/json"));
	}
	
	/** @brief Key used to encrypt backend payloads. */
	UPROPERTY(EditAnywhere)
	FString EncryptionKey = TEXT("");
	/** @brief Backend host name or IP address. */
	UPROPERTY(EditAnywhere)
	FString TargetAddress = TEXT("127.0.0.1");
	/** @brief Port used by the backend endpoint. */
	UPROPERTY(EditAnywhere)
	int32 TargetPort = 80;
	/** @brief Whether requests use HTTPS. */
	UPROPERTY(EditAnywhere)
	bool bUseSecureConnection = false;
	/** @brief Headers included with backend requests by default. */
	UPROPERTY(EditAnywhere)
	TMap<FString, FString> GlobalHeaders;
	/** @brief Default request timeout in seconds. */
	UPROPERTY(EditAnywhere)
	float DefaultRequestTimeout = 5.f;
	/** @brief Maximum number of requests allowed to remain pending. */
	UPROPERTY(EditAnywhere)
	int32 MaxPendingRequestsAllowed = 10;
	
	/** @brief Builds the URL from the configured scheme, host, and port.
	 * @return Backend base URL, omitting standard HTTP and HTTPS ports.
	 */
	FORCEINLINE FString GetURL() const
	{
		const FString Protocol = bUseSecureConnection ? TEXT("https") : TEXT("http");
		
		// Clean up standard web ports to avoid confusing production routers
		if ((bUseSecureConnection && TargetPort == 443) || (!bUseSecureConnection && TargetPort == 80))
		{
			return FString::Printf(TEXT("%s://%s"), *Protocol, *TargetAddress);
		}
       
		return FString::Printf(TEXT("%s://%s:%d"), *Protocol, *TargetAddress, TargetPort);
	
	}
};

/** @brief Associates an identifier and backend implementation with its configuration. */
USTRUCT()
struct FBackendDefinition
{
	GENERATED_BODY()
	
	/** @brief Identifier used to retrieve this backend. */
	UPROPERTY(EditAnywhere)
	FName Id;
	/** @brief UObject class implementing the backend interface. */
	UPROPERTY(EditAnywhere, meta=(MustImplement="/Script/LimenBackend.LimenBackendInterface"))
	TSubclassOf<UObject> Class;
	
	/** @brief Configuration passed to the backend implementation. */
	UPROPERTY(EditAnywhere)
	FBackendConfig Config;
};

/** @brief Project settings controlling creation of backend interfaces. */
UCLASS(Config=Limen)
class LIMENBACKEND_API ULimenBackendDeveloperSettings : public UDeveloperSettings
{
	GENERATED_BODY()
	
public:
	/** @brief Enables creation of the backend game-instance subsystem. */
	UPROPERTY(EditAnywhere, Config)
	bool bUseBackendSubsystem = false;
	/** @brief Backend implementations and their configuration. */
	UPROPERTY(EditAnywhere, Config)
	TArray<FBackendDefinition> BackendInterfaces;

	/** @brief Sets the settings category and section names. */
	ULimenBackendDeveloperSettings()
	{
		CategoryName = TEXT("Game");
		SectionName = TEXT("Limen Backend");
	}
};
