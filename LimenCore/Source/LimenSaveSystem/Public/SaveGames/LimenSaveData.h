// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Interfaces/LimenSaveObjectInterface.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "LimenSaveData.generated.h"


USTRUCT()
struct LIMENSAVESYSTEM_API FObjectSaveData
{
	GENERATED_BODY()
	
public:	
	FObjectSaveData() = default;
	~FObjectSaveData() = default;

	explicit FObjectSaveData(UObject* InObject);
	
	void SaveObjectData(UObject* InObject);	
	bool LoadData(UObject* OutObject);
	const FSoftClassPath& GetObjectClass() const;
	
private:
	UPROPERTY(SaveGame)
	TArray<uint8> ByteData;
	UPROPERTY(SaveGame)
	FSoftClassPath ObjectClass;
	UPROPERTY(SaveGame)
	FName DeterministicId;
};

USTRUCT()
struct LIMENSAVESYSTEM_API FActorSaveData
{
	GENERATED_BODY()
	
public:
	FActorSaveData() = default;
	~FActorSaveData() = default;
	explicit FActorSaveData(AActor* SaveActor);
	FTransform GetActorTransform() const;
	FName GetActorName() const;
	UClass* GetActorClass() const;
	FName GetDeterministicId() const;
	
	/**
	 * 
	 * @param Actor Actor to load the data to
	 */
	void LoadData(AActor* Actor);

	bool operator==(const FActorSaveData& Other) const;
	bool operator==(AActor* Other) const;
	bool IsValid() const;
	explicit operator bool() const;
	bool operator!() const;

protected:
	const TArray<uint8>& GetByteData() const;
	void SetByteData(const TArray<uint8>& NewData);

	void SetActorTransform(const FTransform& InActorTransform);

	void SetActorName(const FName& InActorName);

	void SaveActorData(AActor* InActor);
	bool LoadActorData(AActor* InActor);

private:
	UPROPERTY(SaveGame)
	TArray<uint8> ByteData;
	UPROPERTY(SaveGame)
	FTransform ActorTransform;
	UPROPERTY(SaveGame)
	FName ActorName;
	UPROPERTY(SaveGame)
	TObjectPtr<UClass> ActorClass;
	UPROPERTY(SaveGame)
	FName DeterministicId;
};


UCLASS()
class LIMENSAVESYSTEM_API ULimenSaveData : public USaveGame
{
	GENERATED_BODY()

public:
	bool GetActorSaveData(const FName& ActorName, FActorSaveData& OutSaveData) const;
	bool GetActorSaveData(const int Index, FActorSaveData& OutSaveData) const;
	uint32 GetActorSaveDataCount() const;
	
	bool GetObjectSaveData(const int32 Index, FObjectSaveData& OutSaveData) const;
	uint32 GetObjectSaveDataCount() const;
	
	int32 AddActorSaveData(const FActorSaveData& ActorSaveData);
	int32 AddActorSaveData(AActor* ActorSaveData);
	
	int32 AddObjectSaveData(const FObjectSaveData& ObjectSaveData);
	int32 AddObjectSaveData(UObject* ObjectSaveData);
	
protected:
	UPROPERTY()
	TArray<FActorSaveData> ActorSaveDataList;
	UPROPERTY()
	TArray<FObjectSaveData> ObjectSaveDataList;
	
private:
};
