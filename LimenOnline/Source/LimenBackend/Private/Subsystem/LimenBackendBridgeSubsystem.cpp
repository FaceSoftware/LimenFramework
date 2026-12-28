// Fill out your copyright notice in the Description page of Project Settings.


#include "Subsystem/LimenBackendBridgeSubsystem.h"

#include "Developer/LimenBackendDeveloperSettings.h"
#include "Interfaces/LimenBackendInterface.h"


bool ULimenBackendBridgeSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	if (!Super::ShouldCreateSubsystem(Outer))
	{
		return false;
	}
	
	const auto* Settings = GetDefault<ULimenBackendDeveloperSettings>();
	return Settings->bUseBackendSubsystem && !Settings->BackendInterfaces.IsEmpty();
}

void ULimenBackendBridgeSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	
	const auto Settings = GetDefault<ULimenBackendDeveloperSettings>();

	for (const auto& [Id, Class, Config] : Settings->BackendInterfaces)
	{
		auto* Ptr = NewObject<UObject>(this, Class, NAME_None, RF_Transient);
		
		TStrongObjectPtr ObjectStrongPtr(Ptr);
		TScriptInterface<ILimenBackendInterface> InterfacePtr(Ptr);
		
		check(ObjectStrongPtr.IsValid())
		check(InterfacePtr)
		
		InterfacePtr->InitializeBackend(Config);
		
		BackendInterfaceObjects.Push(ObjectStrongPtr);
		BackendInterfaces.Add(Id, InterfacePtr);
	}
}

void ULimenBackendBridgeSubsystem::Deinitialize()
{
	BackendInterfaces.Empty();
	BackendInterfaceObjects.Reset();
	
	Super::Deinitialize();
}

ILimenBackendInterface* ULimenBackendBridgeSubsystem::GetInterface(const FName& Id) const
{
	const TScriptInterface<ILimenBackendInterface>* Element = BackendInterfaces.Find(Id);
	if (!Element) { return nullptr; }
	return Element->GetInterface();
}
