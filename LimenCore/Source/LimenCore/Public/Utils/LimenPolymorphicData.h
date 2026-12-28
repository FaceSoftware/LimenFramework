// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "LimenCore.h"


/**
 * @brief Type-erased container holding a single trivially copyable value.
 * Stores the value's type ID and raw bytes so it can be serialized and
 * extracted later as the original type.
 */
struct LIMENCORE_API FLimenPolymorphicData
{
public:
	/** @brief Default constructor; produces an empty (untyped) container. */
	FLimenPolymorphicData();
	/** @brief Destructor. */
	~FLimenPolymorphicData();
	/** @brief Move constructor; leaves the source empty. */
	FLimenPolymorphicData(FLimenPolymorphicData&& Other);
	/** @brief Copy constructor; allocates independent storage for the payload. */
	FLimenPolymorphicData(const FLimenPolymorphicData& Other);

	/**
	 * @brief Stores a value of any trivially copyable type, replacing the current contents.
	 * @tparam T Value type; must be trivially copyable.
	 * @param InData Value to store.
	 * @return Reference to this container for chaining.
	 */
	template<class T>
	FLimenPolymorphicData& operator=(const T& InData)
	{
		SetDataInternal(InData);
		return *this;
	}
	/** @brief Copy assignment; replaces the contents with a deep copy of InData. */
	FLimenPolymorphicData& operator=(const FLimenPolymorphicData& InData);

	/**
	 * @brief Checks whether the container currently holds a value of type T.
	 * @tparam T Type to check for.
	 * @return True if the stored type ID and size match T.
	 */
	template<class T>
	bool ContainsDataType() const
	{
		return Data && DataSize == sizeof(T) && DataType == FLimenTypeRegistry::GetTypeID<T>();
	}

	/**
	 * @brief Implicitly extracts the stored value as type T.
	 * @tparam T Type to extract; must match the stored type.
	 */
	template<class T>
	operator T() const
	{
		return As<T>();
	}

	/**
	 * @brief Extracts the stored value as type T.
	 * @tparam T Type to extract; must be trivially copyable and match the stored type.
	 * @return A copy of the stored value.
	 */
	template<class T>
	T As() const
	{
		static_assert(std::is_trivially_copyable_v<T>, "T must be trivially copyable");
		checkf(ContainsDataType<T>(), TEXT("Mismatched type extraction"))
		T Value;
		FMemory::Memcpy(&Value, Data.Get(), sizeof(T));
		return Value;
	}

	/** @brief Serializes the type ID, size and payload to or from an archive. */
	void Serialize(FArchive& Ar);

private:
	/** @brief Type identity of the stored value (FLimenTypeRegistry::GetTypeID). */
	uint32 DataType;
	/** @brief Size in bytes of the stored payload. */
	int32 DataSize;
	/** @brief Owned raw byte storage for the payload. */
	TUniquePtr<std::byte[]> Data;

	/**
	 * @brief Copies a trivially copyable value into owned storage and records its type.
	 * @tparam T Value type; must be trivially copyable.
	 * @param InData Value to store.
	 */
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
