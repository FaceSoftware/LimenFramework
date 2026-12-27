// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "LimenBackendBridgeSubsystem.generated.h"

class ILimenBackendInterface;


/** @brief Creates and provides configured backend interfaces for a game instance.
 * @warning This class is a WIP and may be broken and/or partially implemented.
 */
UCLASS()
class LIMENBACKEND_API ULimenBackendBridgeSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
	
public:
	/** @brief Identifier used when no backend ID is explicitly supplied. */
	inline static FName DefaultBackendId = TEXT("DefaultBackend");

	/** @brief Determines whether this subsystem should exist for its owning object.
	 * @param Outer Object that would own the subsystem.
	 * @return True when backend subsystem creation is enabled.
	 */
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	/** @brief Constructs configured backend instances. @param Collection Subsystem dependency collection. */
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	/** @brief Releases backend interfaces and their owned objects. */
	virtual void Deinitialize() override;
	
	/** @brief Finds a configured backend interface.
	 * @param Id Identifier of the backend to retrieve.
	 * @return The interface, or null when no matching backend exists.
	 */
	ILimenBackendInterface* GetInterface(const FName& Id = DefaultBackendId) const;

private:
	/** @brief Backend interfaces indexed by their configured identifiers. */
	TMap<FName, TScriptInterface<ILimenBackendInterface>> BackendInterfaces;
	/** @brief Strong references keeping backend UObject instances alive. */
	TArray<TStrongObjectPtr<UObject>> BackendInterfaceObjects;
};
