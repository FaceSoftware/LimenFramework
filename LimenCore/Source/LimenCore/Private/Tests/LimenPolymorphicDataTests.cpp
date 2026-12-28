// Copyright FaceSoftware. All rights reserved.

/** @brief Automation tests for FLimenPolymorphicData: round trips, empty state and malformed payload rejection. */
#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "Utils/LimenPolymorphicData.h"

/** @brief Verifies assignment, copying, moving and serialization round trips of typed values. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenPolymorphicDataRoundTripTest, "Limen.Core.PolymorphicData.RoundTrip",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenPolymorphicDataRoundTripTest::RunTest(const FString& Parameters)
{
	FLimenPolymorphicData Original;
	Original = int32(123456);
	TestTrue(TEXT("Assignment records the value type"), Original.ContainsDataType<int32>());
	TestFalse(TEXT("Different type is not reported as present"), Original.ContainsDataType<float>());
	TestEqual(TEXT("Assignment preserves the value"), Original.As<int32>(), int32(123456));

	FLimenPolymorphicData Copy(Original);
	Original = int32(654321);
	TestEqual(TEXT("Copy owns independent storage"), Copy.As<int32>(), int32(123456));
	Copy = Copy;
	TestEqual(TEXT("Self-assignment preserves data"), Copy.As<int32>(), int32(123456));
	FLimenPolymorphicData Assigned;
	Assigned = Copy;
	TestEqual(TEXT("Copy assignment preserves data"), Assigned.As<int32>(), int32(123456));
	FLimenPolymorphicData Moved(MoveTemp(Assigned));
	TestEqual(TEXT("Move construction preserves data"), Moved.As<int32>(), int32(123456));
	TestFalse(TEXT("Moved-from value is empty"), Assigned.ContainsDataType<int32>());
	Assigned = float(2.5f);
	TestTrue(TEXT("Moved-from value can be reused with a new type"), Assigned.ContainsDataType<float>());
	TestEqual(TEXT("Reassignment changes value type"), Assigned.As<float>(), 2.5f);

	TArray<uint8> Bytes;
	FMemoryWriter Writer(Bytes);
	Copy.Serialize(Writer);
	FLimenPolymorphicData Loaded;
	FMemoryReader Reader(Bytes);
	Loaded.Serialize(Reader);
	TestFalse(TEXT("Round trip has no archive error"), Reader.IsError());
	if (TestEqual(TEXT("Loading consumes the payload"), Reader.Tell(), int64(Bytes.Num())))
	{
		TestTrue(TEXT("Loading restores type"), Loaded.ContainsDataType<int32>());
		TestEqual(TEXT("Loading restores value"), Loaded.As<int32>(), int32(123456));
	}
	return true;
}

/** @brief Verifies that empty containers copy, move and serialize without errors. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenPolymorphicDataEmptyTest, "Limen.Core.PolymorphicData.Empty",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenPolymorphicDataEmptyTest::RunTest(const FString& Parameters)
{
	FLimenPolymorphicData Empty;
	FLimenPolymorphicData Copy(Empty);
	FLimenPolymorphicData Moved(MoveTemp(Copy));
	FLimenPolymorphicData Assigned;
	Assigned = int32(42);
	Assigned = Moved;
	TestFalse(TEXT("Copying empty data clears an existing value"), Assigned.ContainsDataType<int32>());
	TArray<uint8> Bytes;
	FMemoryWriter Writer(Bytes);
	Assigned.Serialize(Writer);
	TestFalse(TEXT("Empty data can be saved"), Writer.IsError());
	FLimenPolymorphicData Loaded;
	Loaded = int32(99);
	FMemoryReader Reader(Bytes);
	Loaded.Serialize(Reader);
	TestFalse(TEXT("Empty data can be loaded"), Reader.IsError());
	TestEqual(TEXT("Empty payload consumes only the header"), Reader.Tell(), int64(Bytes.Num()));
	TestFalse(TEXT("Loading empty data clears an existing value"), Loaded.ContainsDataType<int32>());
	return true;
}

/** @brief Verifies that invalid or truncated serialized payloads are rejected and clear the container. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenPolymorphicDataMalformedTest, "Limen.Core.PolymorphicData.Malformed",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenPolymorphicDataMalformedTest::RunTest(const FString& Parameters)
{
	for (int32 Size : { -1, 4, MAX_int32 })
	{
		TArray<uint8> Bytes;
		FMemoryWriter Writer(Bytes);
		uint32 Type = FLimenTypeRegistry::GetTypeID<int32>();
		Writer << Type;
		Writer << Size;
		FLimenPolymorphicData Loaded;
		Loaded = int32(42);
		FMemoryReader Reader(Bytes);
		Loaded.Serialize(Reader);
		TestTrue(FString::Printf(TEXT("Reject invalid or truncated payload size %d"), Size), Reader.IsError());
		TestFalse(TEXT("Failed load clears the previous typed value"), Loaded.ContainsDataType<int32>());
	}
	TArray<uint8> Bytes;
	FMemoryWriter Writer(Bytes);
	uint32 Type = FLimenTypeRegistry::GetTypeID<int32>();
	int32 Size = 1;
	uint8 Payload = 7;
	Writer << Type;
	Writer << Size;
	Writer << Payload;
	FLimenPolymorphicData Loaded;
	FMemoryReader Reader(Bytes);
	Loaded.Serialize(Reader);
	TestFalse(TEXT("A type ID alone cannot permit out-of-bounds extraction"), Loaded.ContainsDataType<int32>());
	return true;
}

#endif