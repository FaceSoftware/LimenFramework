// Copyright FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"

/**
 * @brief Fixed-size 2D grid of elements stored in a flat array with row-major indexing.
 * Call Reserve once to allocate the grid; coordinates are then converted to indices via
 * CoordinateToIndex / IndexToCoordinate.
 */
template<typename T>
class LIMENCORE_API TGridArray
{
public:	
	/** @brief Default constructor; the grid is empty until Reserve is called. */
	TGridArray()
	{
	}

	/** @brief Default destructor. */
	~TGridArray()
	{
	}
	
	/**
	 * @brief Allocates the grid with the given dimensions (row-major, X varies fastest).
	 * @param InSize Grid dimensions; both components must be non-negative and the total size must fit in an int32.
	 */
	void Reserve(FIntVector2 InSize)
	{
		check(InSize.X >= 0 && InSize.Y >= 0);
		const int64 NumElements = static_cast<int64>(InSize.X) * InSize.Y;
		check(NumElements <= MAX_int32);
		Elements.SetNum(static_cast<int32>(NumElements));
		Size = InSize;
	}
	
	/**
	 * @brief Converts a 2D grid coordinate to its flat array index.
	 * @param Coordinate Grid coordinate; must be inside the grid bounds.
	 * @return The row-major flat index (Y * Size.X + X).
	 */
	int32 CoordinateToIndex(const FIntVector2 Coordinate) const
	{
		check(Coordinate.X >= 0)
		check(Coordinate.Y >= 0)
		check(Coordinate.X < Size.X)
		check(Coordinate.Y < Size.Y)
		return Coordinate.Y * Size.X + Coordinate.X;
	}
	/**
	 * @brief Converts a flat array index back to its 2D grid coordinate.
	 * @param Index Flat index; must be a valid index into the element array.
	 * @return The corresponding grid coordinate.
	 */
	FIntVector2 IndexToCoordinate(const int32 Index) const
	{
		check(Elements.IsValidIndex(Index));
		return FIntVector2(Index % Size.X, Index / Size.X);
	}
	
protected:
	
private:
	/** @brief Flat storage holding all grid elements in row-major order. */
	TArray<T> Elements;
	/** @brief Grid dimensions (X = columns, Y = rows). */
	FIntVector2 Size = FIntVector2::ZeroValue;
};
