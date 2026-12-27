# ULimenGlobalRandomStreamUtils

 | |
 :--- | :--- |
 **Module** | `LimenGlobalRandomStream` |
 **Header** | `#include "BlueprintLibraries/LimenGlobalRandomStreamUtils.h"` |
 **Inherits** | `UBlueprintFunctionLibrary` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenGlobalRandomStreamUtils` groups static convenience functions for Blueprint and C++ callers. Its percentage roll and array shuffle consume the shared stream owned by [`ULimenGlobalRandomStreamSubsystem`](limen-global-random-stream-api-ulimen-global-random-stream-subsystem.md); its navigation helper projects points sampled around a circumference onto the current navigation system and chooses among the projected candidates. Projection checks navigability but does not test whether a path connects the origin to the chosen point.

Use the functions when their behavior matches the workflow. The navigation helper requires a valid world context object and a navigation system; it is different from the Behavior Tree service, which searches reachable locations around an actor's origin.

## Properties

This class declares no public or protected properties.

## Functions

### `RandomPercentage`

```cpp
static void RandomPercentage(const double ChanceToWin, bool& bWon);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category = "Limen|Global Random Stream Utils", meta = (WorldContext = "WorldContext", ExpandBoolAsExecs = "bWon"))`.
* **Parameters:** `ChanceToWin` — percentage threshold, conventionally from 0 to 100; `bWon` — output result and Blueprint expanded execution pin. No input clamp is performed.
* **Returns:** Nothing; writes the result to `bWon`.
* **Behavior:** Sets `bWon` to false and exits when `ChanceToWin` is nearly zero, or true and exits when it is nearly 100. Otherwise it uses `check` to assert that the global subsystem exists, calls its lock-protected `GetFraction()`, multiplies the result by 100, and sets `bWon` when that value is less than or equal to `ChanceToWin`. The C++ signature has no world-context parameter, and the implementation does not use a world.

### `ShuffleArray<T>`

```cpp
template <typename T>
static TArray<T> ShuffleArray(const TArray<T>& In);
```
* **Specifiers:** C++ function template; not a `UFUNCTION` and not directly exposed as a Blueprint node.
* **Parameters:** `In` — source array, which is not modified.
* **Returns:** A shuffled copy. Empty and single-element arrays are returned as copies without any swap loop.
* **Behavior:** Copies the input, gets the global random-stream subsystem, and for arrays with more than one element walks every index, selects a random index from the current index through the last index (inclusive), and swaps when the indices differ. It mutates only the copy.

### `GetRandomReachablePointInCircumference`

```cpp
static void GetRandomReachablePointInCircumference(
    UObject* Caller,
    const FVector& Origin,
    const float Radius,
    int32 NumOfPoints,
    FVector& OutLocation,
    bool& bSuccess);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category = "Limen|Global Random Stream Utils", meta = (WorldContext = "Caller"))`.
* **Parameters:** `Caller` — object whose world is used to find the navigation system; `Origin` — center of the candidate circle; `Radius` — signed distance used to place the candidates; `NumOfPoints` — number of evenly spaced candidates to generate; `OutLocation` — receives the chosen projected navigation location; `bSuccess` — receives whether at least one candidate projected successfully.
* **Returns:** Nothing. When unsuccessful, `OutLocation` is not overwritten; `bSuccess` is initialized to false.
* **Behavior:** Returns immediately for a null caller, missing `UNavigationSystemV1`, or missing default navigation data. Otherwise, it generates `NumOfPoints` evenly spaced XY points at `Radius` from `Origin`, projects each with zero projection extent and no navigation filter, and chooses one projected point with `GenerateRandomNumbers` from the shared stream. It does not test path connectivity from the origin. If no candidate projects, it leaves the success flag false. Zero or negative point counts generate no candidates.

## Lifecycle & Usage Notes

These are static helpers and have no object lifecycle or instance state. The navigation helper needs a caller with a world that has an available navigation system and default navigation data for point projection. Its sampling count and radius are not clamped or validated. `RandomPercentage` obtains a fraction through the subsystem's lock-protected `GetFraction()` method, and `ShuffleArray` uses lock-protected `RandomIntRange` draws; each draw is synchronized by the subsystem.

```cpp
#include "BlueprintLibraries/LimenGlobalRandomStreamUtils.h"

bool bWon = false;
ULimenGlobalRandomStreamUtils::RandomPercentage(25.0, bWon);

const TArray<int32> Values{1, 2, 3, 4};
const TArray<int32> Shuffled = ULimenGlobalRandomStreamUtils::ShuffleArray(Values);
```

## Related
* [Random Stream System](limen-global-random-stream-system-random-stream.md)
* [Random Stream Quick Start](limen-global-random-stream-quickstart-random-stream.md)
* [Global Random Stream Subsystem API](limen-global-random-stream-api-ulimen-global-random-stream-subsystem.md)