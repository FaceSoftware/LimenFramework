// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "LimenBackendDeveloperSettings.generated.h"


USTRUCT()
struct FBackendConfig
{
	GENERATED_BODY()
	
	FBackendConfig()
	{
		GlobalHeaders.Add(TEXT("Content-Type"), TEXT("application/json"));
		GlobalHeaders.Add(TEXT("Accept"), TEXT("application/json"));
	}
	
	UPROPERTY(EditAnywhere)
	FString EncryptionKey = TEXT("");
	UPROPERTY(EditAnywhere)
	FString TargetAddress = TEXT("127.0.0.1");
	UPROPERTY(EditAnywhere)
	int32 TargetPort = 80;
	UPROPERTY(EditAnywhere)
	bool bUseSecureConnection = false;
	UPROPERTY(EditAnywhere)
	TMap<FString, FString> GlobalHeaders;
	UPROPERTY(EditAnywhere)
	float DefaultRequestTimeout = 5.f;
	UPROPERTY(EditAnywhere)
	int32 MaxPendingRequestsAllowed = 10;
	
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

USTRUCT()
struct FBackendDefinition
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere)
	FName Id;
	UPROPERTY(EditAnywhere, meta=(MustImplement="/Script/LimenBackend.LimenBackendInterface"))
	TSubclassOf<UObject> Class;
	
	UPROPERTY(EditAnywhere)
	FBackendConfig Config;
};

/**
 * 
 */
UCLASS(Config=Limen)
class LIMENBACKEND_API ULimenBackendDeveloperSettings : public UDeveloperSettings
{
	GENERATED_BODY()
	
public:
	UPROPERTY(EditAnywhere, Config)
	bool bUseBackendSubsystem = false;
	UPROPERTY(EditAnywhere, Config)
	TArray<FBackendDefinition> BackendInterfaces;
	
	ULimenBackendDeveloperSettings()
	{
		CategoryName = TEXT("Game");
		SectionName = TEXT("Limen Backend");
	}
};
