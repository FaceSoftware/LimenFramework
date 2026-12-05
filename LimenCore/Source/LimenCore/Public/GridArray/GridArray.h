// Copyright FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"

/**
 * 
 */
template<typename T>
class LIMENCORE_API TGridArray
{
public:	
	TGridArray()
	{
	}

	~TGridArray()
	{
	}
	
	void Reserve(FIntVector2 InSize)
	{
		check(InSize.X >= 0 && InSize.Y >= 0);
		const int64 NumElements = static_cast<int64>(InSize.X) * InSize.Y;
		check(NumElements <= MAX_int32);
		Elements.SetNum(static_cast<int32>(NumElements));
		Size = InSize;
	}
	
	int32 CoordinateToIndex(const FIntVector2 Coordinate) const
	{
		check(Coordinate.X >= 0)
		check(Coordinate.Y >= 0)
		check(Coordinate.X < Size.X)
		check(Coordinate.Y < Size.Y)
		return Coordinate.Y * Size.X + Coordinate.X;
	}
	FIntVector2 IndexToCoordinate(const int32 Index) const
	{
		check(Elements.IsValidIndex(Index));
		return FIntVector2(Index % Size.X, Index / Size.X);
	}
	
protected:
	
private:
	TArray<T> Elements;
	FIntVector2 Size = FIntVector2::ZeroValue;
};
