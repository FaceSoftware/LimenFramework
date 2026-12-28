// Copyright © 2024 FaceSoftware. All rights reserved.

/** @brief Implementation of FLimenPolymorphicData special members and serialization. */
#include "Utils/LimenPolymorphicData.h"


FLimenPolymorphicData::FLimenPolymorphicData(): DataType(-1), DataSize(0)
{
}

FLimenPolymorphicData::~FLimenPolymorphicData()
{
}

FLimenPolymorphicData::FLimenPolymorphicData(FLimenPolymorphicData&& Other)
{
	DataType = Other.DataType;
	DataSize = Other.DataSize;
	Data = MoveTemp(Other.Data);
	Other.DataType = uint32(-1);
	Other.DataSize = 0;
}

FLimenPolymorphicData::FLimenPolymorphicData(const FLimenPolymorphicData& Other)
{
	DataType = Other.DataType;
	DataSize = Other.DataSize;
	if (DataSize > 0)
	{
		Data = MakeUnique<std::byte[]>(DataSize);
		FMemory::Memcpy(Data.Get(), Other.Data.Get(), DataSize);
	}
}

FLimenPolymorphicData& FLimenPolymorphicData::operator=(const FLimenPolymorphicData& InData)
{
	if (this != &InData)
	{
		DataType = InData.DataType;
		DataSize = InData.DataSize;
		Data.Reset();
		if (DataSize > 0)
		{
			Data = MakeUnique<std::byte[]>(DataSize);
			FMemory::Memcpy(Data.Get(), InData.Data.Get(), DataSize);
		}
	}
	return *this;
}

void FLimenPolymorphicData::Serialize(FArchive& Ar)
{
	Ar << DataType;
	Ar << DataSize;

	if (Ar.IsLoading())
	{
		Data.Reset();
		const int64 TotalSize = Ar.TotalSize();
		const int64 Position = Ar.Tell();
		if (Ar.IsError() || DataSize < 0 ||
			(TotalSize >= 0 && Position >= 0 && (Position > TotalSize || DataSize > TotalSize - Position)))
		{
			DataType = uint32(-1);
			DataSize = 0;
			Ar.SetError();
			return;
		}
		if (DataSize > 0)
		{
			Data = MakeUnique<std::byte[]>(DataSize);
		}
	}
	if (DataSize > 0)
	{
		Ar.Serialize(Data.Get(), DataSize);
	}
	if (Ar.IsLoading() && Ar.IsError())
	{
		DataType = uint32(-1);
		DataSize = 0;
		Data.Reset();
	}
}
