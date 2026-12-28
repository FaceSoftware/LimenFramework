// Copyright Face Software. All Rights Reserved.

/** @brief Automation test for FLimenTypeRegistry: concurrent type ID initialization stays unique and stable. */
#if WITH_DEV_AUTOMATION_TESTS

#include "LimenCore.h"
#include "Async/ParallelFor.h"
#include "Misc/AutomationTest.h"
#include <utility>

namespace
{
/** @brief Unique marker type used to request a distinct type ID per template instantiation. */
template<int32 Index> struct TLimenConcurrentRegistryType {};

/**
 * @brief Initializes many type IDs in parallel and checks they are unique, stable and non-zero.
 * @param Test Automation test to report assertions through.
 * @param Indices Compile-time sequence selecting how many types to check.
 */
template<int32... Indices>
void CheckRegistryTypes(FAutomationTestBase& Test, std::integer_sequence<int32, Indices...>)
{
	using FGetter = uint32(*)();
	const FGetter Getters[] = {&FLimenTypeRegistry::GetTypeID<TLimenConcurrentRegistryType<Indices>>...};
	TArray<uint32> Ids;
	Ids.SetNumUninitialized(sizeof...(Indices));
	ParallelFor(Ids.Num(), [&](int32 Index) { Ids[Index] = Getters[Index](); });
	TSet<uint32> Unique;
	for (int32 Index = 0; Index < Ids.Num(); ++Index)
	{
		Unique.Add(Ids[Index]);
		Test.TestEqual(TEXT("Initialized type identity stays stable"), Getters[Index](), Ids[Index]);
		Test.TestNotEqual(TEXT("Zero is not a registered type identity"), Ids[Index], 0u);
	}
	Test.TestEqual(TEXT("Concurrent initialization assigns distinct type identities"), Unique.Num(), Ids.Num());
}
}

/** @brief Verifies that 128 concurrently initialized type IDs are all distinct and stable. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenTypeRegistryConcurrentTest, "Limen.Core.TypeRegistry.ConcurrentTypeInitialization",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenTypeRegistryConcurrentTest::RunTest(const FString& Parameters)
{
	CheckRegistryTypes(*this, std::make_integer_sequence<int32, 128>{});
	return true;
}

#endif