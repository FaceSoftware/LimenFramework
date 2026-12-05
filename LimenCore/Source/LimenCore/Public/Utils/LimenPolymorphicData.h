// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "LimenCore.h"


/**
 * 
 */
struct LIMENCORE_API FLimenPolymorphicData
{
public:
	FLimenPolymorphicData();
	~FLimenPolymorphicData();
	FLimenPolymorphicData(FLimenPolymorphicData&& Other);
	FLimenPolymorphicData(const FLimenPolymorphicData& Other);

	template<class T>
	FLimenPolymorphicData& operator=(const T& InData)
	{
		SetDataInternal(InData);
		return *this;
	}
	FLimenPolymorphicData& operator=(const FLimenPolymorphicData& InData);

	template<class T>
	bool ContainsDataType() const
	{
		return Data && DataSize == sizeof(T) && DataType == FLimenTypeRegistry::GetTypeID<T>();
	}
	
	template<class T>
	operator T() const
	{
		return As<T>();
	}

	template<class T>
	T As() const
	{
		static_assert(std::is_trivially_copyable_v<T>, "T must be trivially copyable");
		checkf(ContainsDataType<T>(), TEXT("Mismatched type extraction"))
		T Value;
		FMemory::Memcpy(&Value, Data.Get(), sizeof(T));
		return Value;
	}

	void Serialize(FArchive& Ar);

private:
	uint32 DataType;
	int32 DataSize;
	TUniquePtr<std::byte[]> Data;

	template<class T>
	void SetDataInternal(const T& InData)
	{		
		static_assert(std::is_trivially_copyable_v<T>, "T must be trivially copyable");
		DataType = FLimenTypeRegistry::GetTypeID<T>();
		DataSize = sizeof(InData);
		
		Data = MakeUnique<std::byte[]>(DataSize);
		FMemory::Memcpy(Data.Get(), &InData, DataSize);
	}
};
