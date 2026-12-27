# Hint Triggers

## Prerequisites

- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** add these modules to your `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[]
  {
      "Core", "CoreUObject", "Engine", "UMG",
      "LimenHints", "LimenTriggers", "LimenWidgets"
  });
  ```
- **Required Setup:** `UMyJumpHint` and `WBP_Hint` from the [Hint Lifecycle Quick Start](limen-hints-quickstart-hint-lifecycle.md).

No code is needed to show a hint: place a `LimenHintTrigger` in the level and set **Hint Class** to `MyJumpHint` and **Hint Widget Class** to `WBP_Hint`. The hint then stays on screen until its own logic dismisses it. The example below dismisses it when the player leaves the volume.

## Minimal C++ Integration

### 1. Include the Required Headers

```cpp
#include "Objects/LimenHint.h"
#include "Triggers/LimenHintTrigger.h"
```

`LimenHintTrigger.h` only forward-declares `ULimenHint`, so include `Objects/LimenHint.h` as well.

### 2. Core Usage

```cpp
// MyHintTrigger.h
#pragma once

#include "CoreMinimal.h"
#include "Objects/LimenHint.h"
#include "Triggers/LimenHintTrigger.h"
#include "MyHintTrigger.generated.h"

UCLASS()
class AMyHintTrigger : public ALimenHintTrigger
{
    GENERATED_BODY()

public:
    virtual void NotifyActorEndOverlap(AActor* OtherActor) override;
};
```

```cpp
// MyHintTrigger.cpp
#include "MyHintTrigger.h"

#include "GameFramework/Pawn.h"
#include "MyJumpHint.h"

void AMyHintTrigger::NotifyActorEndOverlap(AActor* OtherActor)
{
    Super::NotifyActorEndOverlap(OtherActor);

    const APawn* Pawn = Cast<APawn>(OtherActor);
    // Same filter as the trigger uses to enable the hint.
    if (!Pawn || !Pawn->IsPlayerControlled() || !Pawn->IsLocallyControlled()) { return; }

    UMyJumpHint* Hint = GetHintInstance<UMyJumpHint>();
    if (Hint && Hint->HasEverBeenVisible())
    {
        Hint->Dismiss();
    }
}
```

Place `MyHintTrigger` in the level and set **Hint Class** and **Hint Widget Class** on it.

## Verification

1. Play, and walk into the trigger volume. The hint appears.
2. Walk out. The hint is removed.
3. Walk in again. The hint does not reappear, because it shows once per trigger instance.

## Common Pitfalls

* **Warning `has no loadable, non-abstract HintClass`:** **Hint Class** is empty, cannot be loaded, or is abstract. The trigger does nothing.
* **Nothing appears:** **Hint Widget Class** is not set, the widget is not in the viewport, or no player controller existed at `BeginPlay`.
* **Overlap is ignored:** the overlapping actor is not a locally controlled player pawn, or the collision settings of the trigger and the pawn do not generate overlap events.
* **Pawn starts inside the volume:** place the player start outside it and verify this case in your level.
* **Global hint toggle has no effect:** trigger hints are not managed by `ALimenHintsManager`.
* **Overriding `ComponentBeginOverlap`:** call `Super::ComponentBeginOverlap`, which is what enables the hint.

## Next Steps

* [Architecture: Hint Triggers](limen-hints-system-hint-triggers.md)
* [`ALimenHintTrigger` API Reference](limen-hints-api-a-limen-hint-trigger.md)
* [Hint Lifecycle](limen-hints-system-hint-lifecycle.md)
* [Module Overview](limen-hints-overview.md)
