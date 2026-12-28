// Copyright FaceSoftware. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

/**
 * @brief Thread-safe array wrapper that guards all mutations with a critical section.
 * TArray is inherited privately; use the provided locking operations only.
 */
template<typename T>
struct TAtomicArray : protected TArray<T>
{
public:
	/** @brief Default constructor. */
	TAtomicArray() : TArray<T>()
	{
		
	}
	/** @brief Destructor. */
	~TAtomicArray() {}
	
	/**
	 * @brief Appends an element to the array while holding the lock.
	 * @param Element Value to append.
	 * @return Index at which the element was inserted.
	 */
	int32 Insert(const T& Element)
	{
		FScopeLock Lock(&ArrayLock);
		return TArray<T>::Add(Element);
	}

	/**
	 * @brief Appends a moved element to the array while holding the lock.
	 * @param Element Value to append (moved from).
	 * @return Index at which the element was inserted.
	 */
	int32 Insert(T&& Element)
	{
		FScopeLock Lock(&ArrayLock);
		return TArray<T>::Add(MoveTemp(Element));
	}
	/**
	 * @brief Removes and returns the element at the given index while holding the lock.
	 * @param Index Index of the element to remove.
	 * @return The removed element.
	 */
	T PopAt(int32 Index)
	{
		FScopeLock Lock(&ArrayLock);
		T Element = TArray<T>::operator[](Index);
		TArray<T>::RemoveAt(Index, 1, EAllowShrinking::No);
		return Element;
	}
	/** @brief Releases unused memory while holding the lock. */
	void RemoveInvalid()
    {
    	FScopeLock Lock(&ArrayLock);
    	TArray<T>::Shrink();
    }
	/**
	 * @brief Returns a snapshot copy of the array taken under the lock.
	 * @return Independent copy of the current contents.
	 */
	TArray<T> Copy() const
	{
		FScopeLock Lock(&ArrayLock);
		return TArray<T>(static_cast<const TArray<T>&>(*this));
	}


	// Iterators (const only, to modify elements call PopAt and then Insert)

protected:
	/** @brief Critical section guarding all array access. */
	mutable FCriticalSection ArrayLock;
};
