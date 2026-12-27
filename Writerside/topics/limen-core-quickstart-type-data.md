# Type Registry & Polymorphic Data

## Prerequisites

- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"LimenCore"` to `PublicDependencyModuleNames` (or `PrivateDependencyModuleNames`) in your target's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "LimenCore" });
  ```
- **Other modules:** `Core`.

## Minimal C++ Integration

### 1. Include the Required Headers

```cpp
#include "Utils/LimenPolymorphicData.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
```

`Utils/LimenPolymorphicData.h` includes `LimenCore.h`, which declares `FLimenTypeRegistry`.

### 2. Core Usage

```cpp
struct FHitInfo
{
	int32 Damage;
	float Distance;
};

void RunPolymorphicDataExample()
{
	FLimenPolymorphicData Data;
	Data = FHitInfo{ 25, 340.f };

	if (Data.ContainsDataType<FHitInfo>())
	{
		const FHitInfo Hit = Data.As<FHitInfo>();
		UE_LOG(LogTemp, Log, TEXT("Damage=%d Distance=%.1f"), Hit.Damage, Hit.Distance);
	}

	// In-memory round trip, within the same process only.
	TArray<uint8> Bytes;
	FMemoryWriter Writer(Bytes);
	Data.Serialize(Writer);

	FLimenPolymorphicData Loaded;
	FMemoryReader Reader(Bytes);
	Loaded.Serialize(Reader);

	if (!Reader.IsError() && Loaded.ContainsDataType<FHitInfo>())
	{
		UE_LOG(LogTemp, Log, TEXT("Loaded damage=%d"), Loaded.As<FHitInfo>().Damage);
	}

	// Reassignment changes the stored type.
	Data = int32(7);
	check(!Data.ContainsDataType<FHitInfo>());

	const uint32 IntId = FLimenTypeRegistry::GetTypeID<int32>();
	UE_LOG(LogTemp, Log, TEXT("int32 type ID in this run: %u"), IntId);
}
```

## Verification

Both log lines report a damage of 25 and no assertion fires. The plugin's own automation tests are `Limen.Core.PolymorphicData.RoundTrip`, `Limen.Core.PolymorphicData.Empty`, `Limen.Core.PolymorphicData.Malformed` and `Limen.Core.TypeRegistry.ConcurrentTypeInitialization`.

## Common Pitfalls

* **Exact types only:** storing `2.5f` and reading a `double` fails. Cast explicitly when assigning (`Data = int32(7);`).
* **No converting constructor:** `FLimenPolymorphicData Data = 7;` does not compile. Construct, then assign.
* **Check before `As`:** in Shipping the assertion is gone and a mismatch reads invalid memory.
* **Do not persist or replicate the bytes:** type IDs change with first-use order.
* **Stay inside one module:** passing a container between DLLs in an editor build may fail the type check. <!-- TODO: verify -->
* **String literals:** `Data = "abc";` stores a `char` array that `As` cannot return.

## Next Steps

* [Architecture: Type Registry & Polymorphic Data](limen-core-system-type-data.md)
