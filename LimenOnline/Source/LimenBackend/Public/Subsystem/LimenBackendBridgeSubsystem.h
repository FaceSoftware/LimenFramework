// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "LimenBackendBridgeSubsystem.generated.h"

class ILimenBackendInterface;


/**
 * 
 */
UCLASS()
class LIMENBACKEND_API ULimenBackendBridgeSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
	
public:
	inline static FName DefaultBackendId = TEXT("DefaultBackend");
	
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	
	ILimenBackendInterface* GetInterface(const FName& Id = DefaultBackendId) const;
	
private:
	TMap<FName, TScriptInterface<ILimenBackendInterface>> BackendInterfaces;
	TArray<TStrongObjectPtr<UObject>> BackendInterfaceObjects;
};
