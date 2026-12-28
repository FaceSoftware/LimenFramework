// Copyright Face Software. All Rights Reserved.


#include "SaveGames/LimenSaveData.h"

#include "GameFramework/Actor.h"
#include "Interfaces/LimenSaveObjectInterface.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "Serialization/ObjectAndNameAsStringProxyArchive.h"


FObjectSaveData::FObjectSaveData(UObject* InObject)
{
	SaveObjectData(InObject);
}

void FObjectSaveData::SaveObjectData(UObject* InObject)
{
	ByteData.Empty();

	ILimenSaveObjectInterface* SaveObjectInterface = Cast<ILimenSaveObjectInterface>(InObject);
	check(SaveObjectInterface != nullptr);

	SaveObjectInterface->PreDataSaved();
		
	FMemoryWriter Writer(ByteData);
	FObjectAndNameAsStringProxyArchive Archive(Writer, true);
	Archive.ArIsSaveGame = true;
	InObject->Serialize(Archive);
	ObjectClass = FSoftClassPath(InObject->GetClass());
	DeterministicId = SaveObjectInterface->GetUniqueDeterministicId();

	SaveObjectInterface->PostDataSaved();
}

bool FObjectSaveData::LoadData(UObject* OutObject)
{
	ILimenSaveObjectInterface* ObjectSaveInterface = Cast<ILimenSaveObjectInterface>(OutObject);
	UClass* SavedClass = ObjectClass.TryLoadClass<UObject>();
	if (!ObjectSaveInterface || !SavedClass || !OutObject->IsA(SavedClass) || ByteData.IsEmpty())
	{
		return false;
	}
		
	FMemoryReader Reader(ByteData);
	FObjectAndNameAsStringProxyArchive Archive(Reader, true);
	Archive.ArIsSaveGame = true;
	
	ObjectSaveInterface->PreDataLoaded();
	OutObject->Serialize(Archive);
	if (Archive.IsError()) { return false; }
	ObjectSaveInterface->PostDataLoaded();
	return true;
}

const FSoftClassPath& FObjectSaveData::GetObjectClass() const
{
	return ObjectClass;
}

FName FObjectSaveData::GetDeterministicId() const
{
	return DeterministicId;
}

FActorSaveData::FActorSaveData(AActor* SaveActor)
{	
	SaveActorData(SaveActor);
}

const TArray<uint8>& FActorSaveData::GetByteData() const
{
	return ByteData;
}

void FActorSaveData::SetByteData(const TArray<uint8>& NewData)
{
	ByteData = NewData;
}

FTransform FActorSaveData::GetActorTransform() const
{
	return ActorTransform;
}

void FActorSaveData::SetActorTransform(const FTransform& InActorTransform)
{
	ActorTransform = InActorTransform;
}

FName FActorSaveData::GetActorName() const
{
	return ActorName;
}

UClass* FActorSaveData::GetActorClass() const
{
	return ActorClass.Get();
}

FName FActorSaveData::GetDeterministicId() const
{
	return DeterministicId;
}

bool FActorSaveData::LoadData(AActor* Actor)
{
	if (!Actor) return false;

	return LoadActorData(Actor);
}

bool FActorSaveData::operator==(const FActorSaveData& Other) const
{
	return DeterministicId == Other.DeterministicId;
}

bool FActorSaveData::operator==(AActor* Other) const
{
	if (!Other) return false;

	const TScriptInterface<ILimenSaveObjectInterface> SaveInterface = Other;
	if (!SaveInterface) return false;

	return Other->IsA(ActorClass.Get()) && DeterministicId == SaveInterface->GetUniqueDeterministicId();
}

bool FActorSaveData::IsValid() const
{
	return ActorClass != nullptr;
}

FActorSaveData::operator bool() const
{
	return IsValid();
}

bool FActorSaveData::operator!() const
{
	return !IsValid();
}

void FActorSaveData::SetActorName(const FName& InActorName)
{
	ActorName = InActorName;
}

void FActorSaveData::SaveActorData(AActor* InActor)
{
	TScriptInterface<ILimenSaveObjectInterface> SaveObjectInterface(InActor);
	check(SaveObjectInterface != nullptr);
	
	TArray<uint8> NewByteData;
	FMemoryWriter Writer(NewByteData);

	FObjectAndNameAsStringProxyArchive Archive(Writer, true);
	Archive.ArIsSaveGame = true;

	SaveObjectInterface->PreDataSaved();
	InActor->Serialize(Archive);
	SetByteData(NewByteData);
	SetActorTransform(InActor->GetTransform());
	SetActorName(InActor->GetFName());
	ActorClass = InActor->GetClass(); 
	DeterministicId = SaveObjectInterface->GetUniqueDeterministicId();
	SaveObjectInterface->PostDataSaved();
}

bool FActorSaveData::LoadActorData(AActor* InActor)
{
	ILimenSaveObjectInterface* ObjectSaveInterface = Cast<ILimenSaveObjectInterface>(InActor);
	check(ObjectSaveInterface != nullptr);

	FMemoryReader Reader(GetByteData());
	FObjectAndNameAsStringProxyArchive Archive(Reader, true);
	Archive.ArIsSaveGame = true;

	ObjectSaveInterface->PreDataLoaded();
	InActor->Serialize(Archive);
	if (Archive.IsError()) { return false; }
	// The result is ignored: actors with a static or missing root component may not move, which is not a load failure.
	InActor->SetActorTransform(ActorTransform, false, nullptr, ETeleportType::TeleportPhysics);
	ObjectSaveInterface->PostDataLoaded();
	return true;
}

int ULimenSaveData::AddActorSaveData(const FActorSaveData& ActorSaveData)
{
	const int Index = ActorSaveDataList.Find(ActorSaveData);
	if (Index == INDEX_NONE)
	{
		return ActorSaveDataList.Add(ActorSaveData);
	}

	ActorSaveDataList[Index] = ActorSaveData;
	return Index;
}

int ULimenSaveData::AddActorSaveData(AActor* ActorSaveData)
{
	return AddActorSaveData(FActorSaveData(ActorSaveData));
}

int ULimenSaveData::AddObjectSaveData(const FObjectSaveData& ObjectSaveData)
{
	return ObjectSaveDataList.Add(ObjectSaveData);
}

int ULimenSaveData::AddObjectSaveData(UObject* ObjectSaveData)
{
	return AddObjectSaveData(FObjectSaveData(ObjectSaveData));
}

bool ULimenSaveData::GetActorSaveData(const FName& ActorName, FActorSaveData& OutSaveData) const
{
	const FActorSaveData* SaveData = ActorSaveDataList.FindByPredicate([&ActorName] (const FActorSaveData& CurrentActorSaveData) -> bool
	{
		return CurrentActorSaveData.GetActorName() == ActorName;
	});

	if (SaveData == nullptr)
	{
		return false;
	}

	OutSaveData = *SaveData;
	return true;
}

bool ULimenSaveData::GetActorSaveData(const int Index, FActorSaveData& OutSaveData) const
{
	if (!ActorSaveDataList.IsValidIndex(Index))
	{
		return false;
	}
	
	OutSaveData = ActorSaveDataList[Index];
	return true;
}

uint32 ULimenSaveData::GetActorSaveDataCount() const
{
	return ActorSaveDataList.Num();
}

bool ULimenSaveData::GetObjectSaveData(const int32 Index, FObjectSaveData& OutSaveData) const
{
	if (!ObjectSaveDataList.IsValidIndex(Index))
	{
		return false;
	}
	
	OutSaveData = ObjectSaveDataList[Index];
	return true;
}

uint32 ULimenSaveData::GetObjectSaveDataCount() const
{
	return ObjectSaveDataList.Num();
}
