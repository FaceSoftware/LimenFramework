// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "LimenThreadPoolDeveloperSettings.generated.h"

/** Worker thread priority values supported by the pool configuration. */
UENUM()
enum class EBP_ThreadPriority : uint8
{
	/** Standard worker priority. */
	Normal					= 0x000,
	/** Priority above normal. */
	AboveNormal				= 0x001,
	/** Priority below normal. */
	BelowNormal				= 0x002,
	/** Highest supported worker priority. */
	Highest					= 0x003,
	/** Lowest supported worker priority. */
	Lowest					= 0x004,
	/** Slightly below normal worker priority. */
	SlightlyBelowNormal		= 0x005,
	/** Time-critical worker priority. */
	TimeCritical			= 0x006,
};

/**
 * @brief WINDOWS ONLY!
 */
UCLASS(Config="Limen")
class LIMENTHREADPOOL_API ULimenThreadPoolDeveloperSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** Initializes thread-pool settings with platform defaults. */
	ULimenThreadPoolDeveloperSettings();
	
	/** Enables or disables automatic subsystem creation. */
	UPROPERTY(EditAnywhere, Config)
	bool bUseSubsystem;
	/** Uses the platform's available core count for the worker count. */
	UPROPERTY(EditAnywhere, Config)
	bool bAutoDetermineThreadCount;
	/** Explicit worker count when automatic sizing is disabled. */
	UPROPERTY(EditAnywhere, Config, meta=(EditCondition="!bAutoDetermineThreadCount", ClampMin="0"))
	int32 NumThreadsToUse;
	/** Stack memory allocated to each worker thread, in bytes. */
	UPROPERTY(EditAnywhere, Config, meta=(ClampMin="0"))
	int32 MemoryPerThreadInBytes;
	/** Priority assigned to worker threads. */
	UPROPERTY(EditAnywhere, Config, meta=(ClampMin="0"))
	EBP_ThreadPriority ThreadsPriority;

	/** Returns the configured or platform-determined worker count. */
	int32 GetThreadCount() const;

	/** Returns the settings container name. */
	virtual FName GetContainerName() const override;
	/** Returns the settings category name. */
	virtual FName GetCategoryName() const override;
	/** Returns the settings section name. */
	virtual FName GetSectionName() const override;
#if WITH_EDITOR
	/** Returns the localized settings section title. */
	virtual FText GetSectionText() const override;
	/** Returns the settings section description shown in the editor. */
	virtual FText GetSectionDescription() const override;
#endif
};
