# Actor Interfaces

## Prerequisites

- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"LimenCore"` to `PublicDependencyModuleNames` (or `PrivateDependencyModuleNames`) in your target's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "LimenCore" });
  ```
  The example also needs `"Core"`, `"CoreUObject"`, and `"Engine"`.
- **Required Setup:** A Blueprint actor that adds `LimenToggle` and/or `LimenAnimatedActor` under **Class Settings** and implements the events.

## Minimal C++ Integration

### 1. Include the Required Headers

```cpp
#include "Interfaces/LimenToggle.h"
#include "Interfaces/LimenAnimatedActor.h"
#include "GameFramework/Pawn.h"
```

### 2. Core Usage

<code-block lang="cpp">
<![CDATA[
void ActivateTarget(AActor* Target, APawn* InstigatorPawn)
{
    if (!IsValid(Target))
    {
        return;
    }

    AController* Controller = InstigatorPawn ? InstigatorPawn->GetController() : nullptr;

    if (Target->Implements<ULimenToggle>())
    {
        ILimenToggle::Execute_TurnOn(Target, Controller, InstigatorPawn);
    }

    // ULimenAnimatedActor is not exported, so look the class up by path.
    const UClass* AnimatedInterface = FindObject<UClass>(nullptr, TEXT("/Script/LimenCore.LimenAnimatedActor"));
    if (AnimatedInterface && Target->GetClass()->ImplementsInterface(AnimatedInterface))
    {
        ILimenAnimatedActor::Execute_PlayAnimation(Target);
    }
}
]]>
</code-block>

To turn the object off, call `ILimenToggle::Execute_TurnOff` with the same arguments.

## Verification

Add a **Print String** node to each implemented Blueprint event, then call `ActivateTarget` on the actor. The messages appear on screen.

## Common Pitfalls

* Do not try to override `TurnOn`, `TurnOff`, or `PlayAnimation` in C++.
* Do not call `Execute_` on an object that does not implement the interface; it asserts.
* Do not use `Cast` to detect Blueprint implementations.
* Run the call on every machine that must see the effect. Nothing is replicated.

## Next Steps

* [Architecture: Actor Interfaces](limen-core-system-actor-interfaces.md)
