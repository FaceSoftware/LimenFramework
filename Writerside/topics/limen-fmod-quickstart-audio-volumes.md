# Audio Volumes

## Prerequisites
- **Plugin:** `LimenFMOD` enabled in your `.uproject` or `.uplugin`. It depends on the `FMODStudio` and `LimenCore` plugins.
- **Module Dependency:** Needed only for C++ use. Add the following to your target module's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "FMODStudio", "LimenCore", "LimenFMOD" });
  ```
- **Required Setup:**
  - An FMOD event suited to 2D playback, with its bank loaded.
  - Trigger actors that generate overlap events and overlap the volume's box.

## Minimal C++ Integration

You can use volumes without code. Place a **Limen FMOD Audio Volume** in the level, size **VolumeBounds**, and set **Audio Event**, **Actors Allowed To Trigger** and **Priority**.

A C++ subclass is useful for shared defaults.

### 1. Include the Required Headers
```cpp
#include "Managers/LimenFMODAudioVolume.h"
#include "Components/BoxComponent.h"
```

### 2. Core Usage

`MyMusicVolume.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Managers/LimenFMODAudioVolume.h"
#include "MyMusicVolume.generated.h"

UCLASS()
class AMyMusicVolume : public ALimenFMODAudioVolume
{
	GENERATED_BODY()

public:
	AMyMusicVolume();
};
```

`MyMusicVolume.cpp`:

```cpp
#include "MyMusicVolume.h"

#include "Components/BoxComponent.h"
#include "MyCharacter.h"

AMyMusicVolume::AMyMusicVolume()
{
	VolumeBounds->InitBoxExtent(FVector(500.f, 500.f, 200.f));

	// Exact class match: list the class that is actually spawned.
	ActorsAllowedToTrigger.Add(AMyCharacter::StaticClass());
	Priority = 10;
}
```

`MyCharacter.h` stands for your own pawn header. If you spawn a Blueprint child of that class, add the Blueprint class to the list in the editor instead.

Assign **Audio Event** in a Blueprint child or on each placed volume.

### 3. Layering volumes

To have a room override the music of a larger area:

1. Place a large volume with `Priority = 0`.
2. Place a smaller volume inside it, or partly overlapping it, with `Priority = 10`.
3. Set the same allow list on both, so that the same actors count in each.

Entering the room starts the room event and stops the area event. While the room is occupied, the area event does not start. Leaving the room back into the area starts the area event again. Leaving both areas leaves both silent.

## Verification

1. Walk into the volume. The event should start.
2. Walk out. It should stop with its authored fadeout.
3. With two nested volumes, confirm that only one event is audible in each area.
4. Start play inside both volumes. Only the higher-priority event should remain audible.

The module writes no log messages for this system.

## Common Pitfalls

* **Blueprint or subclass pawn not listed:** the allow list matches the exact class only.
* **Empty allow list:** any actor that overlaps the box counts, such as projectiles, physics props or AI. Only other audio volumes are excluded.
* **Different allow lists on layered volumes:** the higher volume suppresses only while it holds an actor that its own list allows.
* **Equal priorities:** both events play.
* **Changed collision settings:** if the two boxes no longer overlap each other, priority has no effect.
* **Removing the higher volume:** destroying it does not restart the lower event.
* **Multiplayer:** restrict triggers as far as the class list allows. Remote players of the same class also start the 2D event on your machine.
* **Expecting it to pause:** volume events ignore the Limen pause state.

## Next Steps
* [Architecture: Audio Volumes](limen-fmod-system-audio-volumes.md)
* [Pause-Aware Audio](limen-fmod-quickstart-pause-aware-audio.md)
* [Module Overview](limen-fmod-module-overview.md)
