// Copyright FaceSoftware. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/SoftObjectPtr.h"
#include "LimenSoftObjectPtr.generated.h"


/**
 * @brief Blueprint-friendly soft object pointer that optionally holds a hard reference after loading.
 */
USTRUCT(BlueprintType)
struct LIMENCORE_API FLimenSoftObjectPtr
{
	GENERATED_BODY()

public:
	/** @brief Starts an asynchronous load without a completion callback. */
	void LoadAsync()
	{
		LoadAsync(TFunction<void(UObject*)>());
	}
	/**
	 * @brief Starts an asynchronous load and invokes the callback when it completes.
	 * The loaded object is also kept alive via a strong reference.
	 * @tparam T Expected type of the loaded object; the result is cast to T (may be null on mismatch).
	 * @param Callback Invoked with the loaded object once loading finishes.
	 */
	template<typename T>
	void LoadAsync(const TFunction<void(T*)>& Callback)
	{
		if (SoftPtr.IsNull()) return;
		
		SoftPtr.LoadAsync(FLoadSoftObjectPathAsyncDelegate::CreateLambda([this, Callback]
			(const FSoftObjectPath&, UObject* Ptr)
		{
			T* LoadedObject = Cast<T>(Ptr);
			if (Callback.IsSet()) Callback(LoadedObject);
			StrongPtr = TStrongObjectPtr(LoadedObject);
		}));
	}
	/**
	 * @brief Loads the object synchronously and keeps a hard reference to it.
	 * @tparam T Expected type of the loaded object.
	 * @return The loaded object cast to T, or nullptr on mismatch.
	 */
	template<typename T>
	T* LoadSynchronous()
	{
		StrongPtr = TStrongObjectPtr(SoftPtr.LoadSynchronous());
		return Cast<T>(StrongPtr.Get());
	}
	/** @brief Loads the object synchronously and keeps a hard reference to it. */
	void LoadSynchronous()
	{
		StrongPtr = TStrongObjectPtr(SoftPtr.LoadSynchronous());
	}
	/** @brief Releases the hard reference, allowing the loaded object to be garbage collected. */
	void ReleaseHardRef()
	{
		StrongPtr.Reset();
	}
	
	/**
	 * @brief Implicitly converts to the requested type using the currently held strong reference.
	 * @tparam T Expected type of the loaded object.
	 */
	template<typename T>
	operator T()
	{
		return Cast<T>(StrongPtr.Get());
	}
	/**
	 * @brief Returns the held object cast to the requested type.
	 * @tparam T Expected type of the loaded object.
	 * @return The object as T, or nullptr if not loaded or type mismatched.
	 */
	template<typename T>
	T* Get()
	{
		return Cast<T>(StrongPtr.Get());
	}
	/** @return True if a hard reference to a loaded object is held. */
	bool IsValid() const
	{
		return StrongPtr.IsValid();
	}
	/** @return True if the soft pointer has no asset path assigned. */
	bool IsNull() const
	{
		return SoftPtr.IsNull();
	}

	/** @return A copy of the underlying soft object pointer. */
	TSoftObjectPtr<UObject> SoftObjectPtr() const
	{
		return SoftPtr;
	}

protected:
	/** @brief The soft reference to the target asset. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TSoftObjectPtr<UObject> SoftPtr;

	/** @brief Hard reference keeping a loaded object alive; empty until loaded. */
	TStrongObjectPtr<UObject> StrongPtr;
};
