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
		if (*this != &InData)
		{
			SetDataInternal(InData);
		}
		return *this;
	}
	FLimenPolymorphicData& operator=(const FLimenPolymorphicData& InData);

	template<class T>
	bool ContainsDataType() const
	{
		return DataType == FLimenTypeRegistry::GetTypeID<T>();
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
		return *reinterpret_cast<T*>(Data.Get());
	}

	void Serialize(FArchive& Ar);

private:
	uint32 DataType;
	int32 DataSize;
	TUniquePtr<std::byte[]> Data;

	template<class T>
	void SetDataInternal(const T& InData)
	{		
		DataType = FLimenTypeRegistry::GetTypeID<T>();
		DataSize = sizeof(InData);
		
		Data = MakeUnique<std::byte[]>(DataSize);
		FMemory::Memcpy(Data.Get(), &InData, DataSize);
	}
};
