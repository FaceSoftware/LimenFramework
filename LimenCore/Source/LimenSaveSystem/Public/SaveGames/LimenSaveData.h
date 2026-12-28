// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Interfaces/LimenSaveObjectInterface.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "LimenSaveData.generated.h"


/** @brief Serialized object payload and identity stored in a save game. */
USTRUCT()
struct LIMENSAVESYSTEM_API FObjectSaveData
{
	GENERATED_BODY()
	
public:	
	/** @brief Creates an empty object save record. */
	FObjectSaveData() = default;
	/** @brief Destroys this object save record. */
	~FObjectSaveData() = default;

	/** @brief Captures saveable data and identity from an object. */
	explicit FObjectSaveData(UObject* InObject);
	
	/** @brief Serializes saveable data from the specified object. */
	void SaveObjectData(UObject* InObject);	
	/** @brief Applies this record to an object. @return True if data was loaded. */
	bool LoadData(UObject* OutObject);
	/** @brief Returns the saved object's class path. */
	const FSoftClassPath& GetObjectClass() const;
	/** @brief Returns the stable identifier of the saved object. */
	FName GetDeterministicId() const;
	
private:
	/** @brief Serialized bytes representing the object's SaveGame properties. */
	UPROPERTY(SaveGame)
	TArray<uint8> ByteData;
	/** @brief Class path of the object represented by this record. */
	UPROPERTY(SaveGame)
	FSoftClassPath ObjectClass;
	/** @brief Stable identifier of the saved object. */
	UPROPERTY(SaveGame)
	FName DeterministicId;
};

/** @brief Serialized actor state, transform, class, name, and identity. */
USTRUCT()
struct LIMENSAVESYSTEM_API FActorSaveData
{
	GENERATED_BODY()
	
public:
	/** @brief Creates an empty actor save record. */
	FActorSaveData() = default;
	/** @brief Destroys this actor save record. */
	~FActorSaveData() = default;
	/** @brief Captures the actor's saveable state and metadata. */
	explicit FActorSaveData(AActor* SaveActor);
	/** @brief Returns the actor transform captured in this record. */
	FTransform GetActorTransform() const;
	/** @brief Returns the saved actor name. */
	FName GetActorName() const;
	/** @brief Returns the saved actor class. */
	UClass* GetActorClass() const;
	/** @brief Returns the stable identifier of the saved actor. */
	FName GetDeterministicId() const;
	
	/**
	 * @brief Applies this record's data and transform to an actor.
	 * @param Actor Actor that receives the saved data.
	 * @return True if loading succeeded, false if the actor is null or deserialization failed.
	 * On failure the actor may already be partially deserialized.
	 * The transform may not be applied to actors with a static or missing root component; this is not a failure.
	 */
	bool LoadData(AActor* Actor);

	/** @brief Compares this record with another actor save record. */
	bool operator==(const FActorSaveData& Other) const;
	/** @brief Tests whether this record represents the specified actor. */
	bool operator==(AActor* Other) const;
	/** @brief Returns whether this record contains a valid actor entry. */
	bool IsValid() const;
	/** @brief Converts this record to its validity state. */
	explicit operator bool() const;
	/** @brief Returns whether this record is invalid. */
	bool operator!() const;

protected:
	/** @brief Returns the serialized actor property bytes. */
	const TArray<uint8>& GetByteData() const;
	/** @brief Replaces the serialized actor property bytes. */
	void SetByteData(const TArray<uint8>& NewData);

	/** @brief Sets the saved actor transform. */
	void SetActorTransform(const FTransform& InActorTransform);

	/** @brief Sets the saved actor name. */
	void SetActorName(const FName& InActorName);

	/** @brief Captures saveable properties from an actor. */
	void SaveActorData(AActor* InActor);
	/**
	 * @brief Applies saved properties and transform to an actor.
	 * @return True if loading succeeded. On failure the actor may already be partially deserialized.
	 */
	bool LoadActorData(AActor* InActor);

private:
	/** @brief Serialized bytes representing the actor's SaveGame properties. */
	UPROPERTY(SaveGame)
	TArray<uint8> ByteData;
	/** @brief Transform captured for the actor. */
	UPROPERTY(SaveGame)
	FTransform ActorTransform;
	/** @brief Name captured for the actor. */
	UPROPERTY(SaveGame)
	FName ActorName;
	/** @brief Class captured for the actor. */
	UPROPERTY(SaveGame)
	TObjectPtr<UClass> ActorClass;
	/** @brief Stable identifier used to match the actor to saved data. */
	UPROPERTY(SaveGame)
	FName DeterministicId;
};


/** @brief Save-game object containing actor and object save records. */
UCLASS()
class LIMENSAVESYSTEM_API ULimenSaveData : public USaveGame
{
	GENERATED_BODY()

public:
	/** @brief Finds actor data by actor name. */
	bool GetActorSaveData(const FName& ActorName, FActorSaveData& OutSaveData) const;
	/** @brief Finds actor data by array index. */
	bool GetActorSaveData(const int Index, FActorSaveData& OutSaveData) const;
	/** @brief Returns the number of actor records. */
	uint32 GetActorSaveDataCount() const;
	
	/** @brief Finds object data by array index. */
	bool GetObjectSaveData(const int32 Index, FObjectSaveData& OutSaveData) const;
	/** @brief Returns the number of object records. */
	uint32 GetObjectSaveDataCount() const;
	
	/** @brief Adds an actor save record and returns its index. */
	int32 AddActorSaveData(const FActorSaveData& ActorSaveData);
	/** @brief Captures an actor and adds its save record. */
	int32 AddActorSaveData(AActor* ActorSaveData);
	
	/** @brief Adds an object save record and returns its index. */
	int32 AddObjectSaveData(const FObjectSaveData& ObjectSaveData);
	/** @brief Captures an object and adds its save record. */
	int32 AddObjectSaveData(UObject* ObjectSaveData);
	
protected:
	/** @brief Actor records contained in this save game. */
	UPROPERTY()
	TArray<FActorSaveData> ActorSaveDataList;
	/** @brief Object records contained in this save game. */
	UPROPERTY()
	TArray<FObjectSaveData> ObjectSaveDataList;
	
private:
};
