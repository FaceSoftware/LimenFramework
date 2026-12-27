# Archive Pickup

## Prerequisites
- **Plugin:** `LimenInteraction` enabled in your `.uproject` or `.uplugin`. It depends on `LimenCore` and `Niagara`.
- **Module Dependency:** Add `"LimenArchives"` to your module's `.Build.cs`, with the modules that the pickup class builds on:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[]
  {
      "Core", "CoreUObject", "Engine", "UMG",
      "LimenArchives", "LimenInteraction", "LimenCore", "LimenStorage", "LimenWidgets"
  });
  ```
- **Required Setup:**
  - A concrete `ULimenArchive` subclass. This page uses `UMyExplorerJournal` from the [Archive Collection quick start](limen-archives-quickstart-archive-collection.md).
  - A working `LimenInteraction` setup, so that the player can interact with `ALimenInteractable` actors. `ALimenArchiveItem` itself only reacts to the interaction. See [Interaction Detection](limen-interaction-quickstart-interaction-detection.md) and [Interactables](limen-interaction-quickstart-interactables.md).

## Minimal C++ Integration

### 1. Include the Required Headers
```cpp
#include "Items/LimenArchiveItem.h"
```

### 2. Core Usage

`MyJournalPickup.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Items/LimenArchiveItem.h"
#include "MyJournalPickup.generated.h"

UCLASS()
class AMyJournalPickup : public ALimenArchiveItem
{
	GENERATED_BODY()

public:
	explicit AMyJournalPickup(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
};
```

`MyJournalPickup.cpp`:

```cpp
#include "MyJournalPickup.h"

#include "MyArchiveTypes.h"

AMyJournalPickup::AMyJournalPickup(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	BoundArchiveClass = UMyExplorerJournal::StaticClass();
	InteractAnimationTime = 1.f;
}
```

### 3. Set up the actor in the editor

1. Create a Blueprint child of `AMyJournalPickup`.
2. Add a visible mesh and configure the interaction components that your `LimenInteraction` setup requires.
3. Implement the **Interact Animation** event, using **Animation Time** as the duration.
4. Place the Blueprint in a level. You can override **Bound Archive Class** on each placed instance.

Without an animation, leave `InteractAnimationTime` at its default of `0` and the actor is removed immediately.

## Verification

1. Delete the `ArchivesData` save slot, then start Play In Editor.
2. Interact with the pickup. The animation plays and the actor disappears after one second.
3. `HasAlreadyBeenArchived()` now returns `true`, and `ULimenArchiveSubsystem::GetItem<UMyExplorerJournal>()` returns the entry.
4. Restart the session. The pickup is hidden from the start.

## Common Pitfalls

* **No bound class, or an abstract one.** Interaction does nothing and logs nothing.
* **Pickup is missing on every run.** The archive is already in the `ArchivesData` slot. This also applies after starting a new game.
* **Nothing happens when interacting.** `Interact` is called by `LimenInteraction`. Check the interaction setup first.
* **Animation event never fires.** It is skipped when `InteractAnimationTime` is zero, nearly zero, or negative.
* **Binding a parent archive class.** Only an entry of exactly the bound class removes the pickup, both live and on `BeginPlay`. Collecting a subclass does not.
* **Overriding `BeginPlay` or `Interact` without calling `Super`.** The actor then does not register its handler, remove itself, or collect.
* **Multiplayer.** The entry is added only on the machine that runs `Interact`, and is not replicated.

## Next Steps
* [Architecture: Archive Pickup](limen-archives-system-archive-pickup.md)
* [`ALimenArchiveItem` API Reference](limen-archives-api-alimen-archive-item.md)
* [Archive Collection](limen-archives-system-archive-collection.md)
* [Module Overview](limen-archives-overview.md)
