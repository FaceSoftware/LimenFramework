# Random Stream

## Prerequisites
- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"LimenGlobalRandomStream"` to `PublicDependencyModuleNames` (or `PrivateDependencyModuleNames`) in your target's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[]
  {
      "Core", "CoreUObject", "Engine", "LimenGlobalRandomStream"
  });
  ```
- **Engine version:** The module appears to require Unreal Engine 5.5 or later. See the [Module Overview](limen-global-random-stream-overview.md).

No Project Settings, Data Assets, Gameplay Tags, or INI entries are needed. The engine creates the subsystem automatically.

## Minimal C++ Integration

The example actor seeds the stream and then uses each kind of draw. Replace `YOURGAME_API` with your module's export macro.

### 1. Declare the Actor
```cpp
// RandomStreamExample.h
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RandomStreamExample.generated.h"

UCLASS()
class YOURGAME_API ARandomStreamExample : public AActor
{
	GENERATED_BODY()

public:
	ARandomStreamExample();

	UPROPERTY(EditAnywhere, Category = "Random")
	int32 Seed = 1234;

protected:
	virtual void BeginPlay() override;
};
```

### 2. Include the Required Headers
```cpp
#include "BlueprintLibraries/LimenGlobalRandomStreamUtils.h"
#include "Subsystems/LimenGlobalRandomStreamSubsystem.h"
```

### 3. Core Usage
```cpp
// RandomStreamExample.cpp
#include "RandomStreamExample.h"

#include "BlueprintLibraries/LimenGlobalRandomStreamUtils.h"
#include "Components/SceneComponent.h"
#include "Subsystems/LimenGlobalRandomStreamSubsystem.h"

ARandomStreamExample::ARandomStreamExample()
{
	// Gives the actor a location in the level for the navigation helper.
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ARandomStreamExample::BeginPlay()
{
	Super::BeginPlay();

	ULimenGlobalRandomStreamSubsystem* Random = ULimenGlobalRandomStreamSubsystem::Get();

	// Restarts the sequence for every consumer in this process.
	Random->SetSeed(Seed);

	// Single draws. Bounds can be passed in either order.
	const int32 Gold = Random->RandomIntRange(10, 50);
	const uint8 Rarity = Random->RandomIntRange<uint8>(0, 3);
	const float Scale = Random->RandomFloatRange(0.9f, 1.1f);

	// Three different slots from 0..9.
	const TArray<int32> Slots = Random->GenerateRandomUniqueNumbers(0, 9, 3);

	// Five even rolls from 1..20. Repeats are allowed.
	const TArray<int32> EvenRolls = Random->GenerateValidRandomNumbers(1, 20, 5,
		[](const int32 Value) { return Value % 2 == 0; });

	// 25 percent chance. The argument is a percentage, not a fraction.
	bool bCritical = false;
	ULimenGlobalRandomStreamUtils::RandomPercentage(25.0, bCritical);

	// Returns a shuffled copy. Items is not modified.
	const TArray<FName> Items = { FName(TEXT("Sword")), FName(TEXT("Bow")), FName(TEXT("Staff")) };
	const TArray<FName> Shuffled = ULimenGlobalRandomStreamUtils::ShuffleArray(Items);

	// Direct FRandomStream access under the subsystem lock. Do not keep the reference.
	FVector Direction = FVector::ZeroVector;
	Random->WithLockedStream([&Direction](FRandomStream& Stream)
	{
		Direction = Stream.VRand();
	});

	// Needs a navmesh around the actor.
	FVector Destination = FVector::ZeroVector;
	bool bFound = false;
	ULimenGlobalRandomStreamUtils::GetRandomReachablePointInCircumference(
		this, GetActorLocation(), 500.f, 8, Destination, bFound);

	UE_LOG(LogTemp, Log, TEXT("Gold=%d Rarity=%d Scale=%.3f Critical=%d"),
		Gold, static_cast<int32>(Rarity), Scale, bCritical ? 1 : 0);
	UE_LOG(LogTemp, Log, TEXT("Slots=%d,%d,%d EvenRolls=%d FirstItem=%s"),
		Slots[0], Slots[1], Slots[2], EvenRolls.Num(), *Shuffled[0].ToString());
	UE_LOG(LogTemp, Log, TEXT("Direction=%s Found=%d Destination=%s"),
		*Direction.ToString(), bFound ? 1 : 0, *Destination.ToString());
}
```

### Blueprint

- Get the **Limen Global Random Stream Subsystem** node to call `Set Seed`, `Set Seed With Current Time`, `Random Int Range`, `Random Float Range`, `Get Fraction`, and the two unfiltered batch functions.
- Under **Limen > Global Random Stream Utils**, use `Random Percentage` and `Get Random Reachable Point In Circumference`.
- `ShuffleArray`, the filtered batch methods, `RandomFloat`, `WithLockedStream`, and the deprecated `GetGlobalRandomStream` are C++ only.

<note>
<p><code>Random Int Range</code>, <code>Random Float Range</code>, and <code>Get Fraction</code> are Blueprint pure nodes. A pure node runs again for each node that reads its output. Store the result in a variable if you need the same value twice.</p>
</note>

## Verification

1. Place one `ARandomStreamExample` in a level and press Play. Note the logged values.
2. Stop and press Play again. With the same `Seed`, and no other code drawing during `BeginPlay`, the values match.
3. Change `Seed` and confirm that the values change.
4. Run the automation tests filtered on `Limen.GlobalRandomStream`.

## Common Pitfalls

- **The editor seed is always 0, but only at startup.** The subsystem lives as long as the editor process, so later PIE sessions continue the sequence. Call `SetSeed` for repeatable runs.
- **One stream for everything.** `SetSeed` restarts the sequence for all consumers. Seed in one place, such as at the start of a match, not in each actor as the single-actor example does.
- **Order matters.** A new draw added anywhere shifts all later results for the same seed.
- **Not replicated.** Roll on the server and replicate the outcome.
- **`RandomPercentage` takes 0–100.** Passing `0.25` gives a 0.25 percent chance.
- **Filtered batches can be short.** Check `Num()` before indexing when you pass your own predicate.
- **Deprecated stream access.** `GetGlobalRandomStream()` lets the stream escape its lock. Use `WithLockedStream()`.
- **Navigation helper.** It only tests points on the edge of the circle, so it can fail even when there is reachable space inside it. Check `bSuccess`; `OutLocation` is not written on failure.

## Next Steps
* [Architecture: Random Stream](limen-global-random-stream-system-random-stream.md)
* [`ULimenGlobalRandomStreamSubsystem` API Reference](limen-global-random-stream-api-ulimen-global-random-stream-subsystem.md)
* [Quick Start: Behavior Tree Nodes](limen-global-random-stream-quickstart-behavior-tree-nodes.md)
* [Module Overview](limen-global-random-stream-overview.md)
