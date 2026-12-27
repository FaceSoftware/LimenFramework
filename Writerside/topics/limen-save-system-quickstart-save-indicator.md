# Save Indicator

## Prerequisites
- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"LimenSaveSystem"` to `PublicDependencyModuleNames` (or `PrivateDependencyModuleNames`) in your target's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "LimenSaveSystem" });
  ```
- **Required Setup:** A Widget Blueprint derived from `LimenSaveWidget`, assigned as **Save Widget Class**.

## Setup

### Create the Widget

1. Create a Widget Blueprint with `LimenSaveWidget` as its parent class, for example `WBP_SaveIndicator`.
2. Design the indicator.
3. Implement the **Save Started** and **Save Finished** events if it needs to start or stop its own effects.

### Assign the Widget

Open **Project Settings → Game → Limen - Save System** and set **Save Widget Class**.

To make sure the value is shared with your team and packaged builds, check that `Config/DefaultLimen.ini` contains it. Add it by hand if it does not, using your own asset path:

```ini
[/Script/LimenSaveSystem.LimenSaveSystemDeveloperSettings]
SaveWidgetClass=/Game/UI/WBP_SaveIndicator.WBP_SaveIndicator_C
```

## Minimal C++ Integration

No C++ is needed to drive the indicator. The code below checks the configuration and triggers a test save.

### 1. Include the Required Headers
```cpp
#include "DeveloperSettings/LimenSaveSystemDeveloperSettings.h"
#include "SaveGames/LimenSaveData.h"
#include "Subsystems/LimenSaveSubsystem.h"
#include "Widgets/LimenSaveWidget.h"
```

### 2. Core Usage
```cpp
void TestSaveIndicator(const UWorld* World)
{
	const ULimenSaveSystemDeveloperSettings* Settings = GetDefault<ULimenSaveSystemDeveloperSettings>();
	UE_LOG(LogTemp, Log, TEXT("Save widget class: %s"), *GetNameSafe(Settings->SaveWidgetClass.Get()));

	// Writes an empty save to a throwaway slot.
	if (ULimenSaveSubsystem* SaveSubsystem = ULimenSaveSubsystem::Get(World))
	{
		SaveSubsystem->SaveDataAsync<ULimenSaveData>(TEXT("IndicatorTest"), nullptr);
	}
}
```

Call it during play, for example from an actor's input handler, with `GetWorld()`.

## Verification
1. The log prints your widget class, not `None`.
2. **Save Started** fires when the function runs, and **Save Finished** fires when the write completes.
3. The indicator is visible on screen between the two. Because a small save finishes quickly, add a `Print String` to each event if you cannot see it.

## Common Pitfalls
- **Nothing on screen.** The module calls `ShowWidget()` but not `AddToViewport`. If the events fire and nothing is visible, check **Is In Viewport** inside **Save Started** and add the widget there if necessary.
- **Synchronous save.** `SaveData` never shows the indicator. Use `SaveDataAsync`.
- **Loading.** The indicator is not shown for loads.
- **Setting changed during play.** Restart the play session so a new widget is created.
- **Widget creation failed.** For example, an abstract class cannot be created. Saving still works without an indicator. Look for a `LogLimenSaveSubsystem` warning in the log.
- **Success or failure.** **Save Finished** fires for both. Bind to `OnSaveStateChanged` to tell them apart.

<!-- TODO: verify whether ULimenWidget::ShowWidget (LimenWidgets, outside this module) adds the widget to the viewport; if it does, the "Nothing on screen" workaround is unnecessary -->

## Next Steps
* [Architecture: Save Indicator](limen-save-system-system-save-indicator.md)
* [`ULimenSaveWidget` API Reference](limen-save-system-api-ulimen-save-widget.md)
* [Quick Start: Slot Persistence](limen-save-system-quickstart-slot-persistence.md)
