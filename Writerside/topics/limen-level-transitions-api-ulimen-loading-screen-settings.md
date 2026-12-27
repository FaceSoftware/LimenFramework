# ULimenLoadingScreenSettings

 | |
 :--- | :--- |
 **Module** | `LimenLevelTransitions` |
 **Header** | `#include "Developer/LimenLoadingScreenSettings.h"` |
 **Inherits** | `UDeveloperSettings` |
 **Reflection** | `UCLASS(Config="Limen")` |

## Purpose & Role

`ULimenLoadingScreenSettings` is the project-wide configuration source used by `ULimenLevelTransitionSubsystem`. It selects the liaison class, maps worlds to loading-screen parameter assets, and supplies a fallback parameter asset for maps without a specific entry. Its settings section is registered under **Project Settings > Game > Limen - Loading Screens**, and its values are stored in the `Limen` config category.

The subsystem synchronously loads the selected liaison class before it is created, copies the map/fallback references during initialization, and uses the editor-only flag to decide whether it should exist in editor builds. See [the subsystem API](limen-level-transitions-api-ulimen-level-transition-subsystem.md).

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `LoadingScreenLiaison` | `TSoftClassPtr<ULimenLoadingScreenLiaison>` | `ULimenMoviePlayerLoadingScreenLiaison::StaticClass()` | `EditAnywhere, Config` | Concrete liaison class used by the subsystem. A null, unloadable, or abstract class prevents a backend from being created. |
 `LoadingScreens` | `TMap<TSoftObjectPtr<UWorld>, TSoftObjectPtr<ULimenLoadingScreenParameters>>` | Empty map | `EditAnywhere, Config` | Per-world parameter assets. The backends match the destination map name to the configured world's package/asset name; a missing or unloadable entry falls through to `DefaultLoadingScreen`. |
 `DefaultLoadingScreen` | `TSoftObjectPtr<ULimenLoadingScreenParameters>` | Null soft reference | `EditAnywhere, Config` | Fallback parameter asset used when a map has no matching loaded map-specific parameters. |
 `bDisplayLoadingScreenInEditor` | `bool` | `true` in editor builds; property is compiled only with `WITH_EDITORONLY_DATA` | `EditAnywhere, Config` | Controls whether `ULimenLevelTransitionSubsystem::ShouldCreateSubsystem` permits subsystem creation in editor builds. |

## Functions

### `ULimenLoadingScreenSettings`
```cpp
ULimenLoadingScreenSettings();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Sets `CategoryName` to `Game` and `SectionName` to `Limen - Loading Screens`. In editor builds it initializes `bDisplayLoadingScreenInEditor` to `true`. The in-class initializers supply the default MoviePlayer class and empty map/fallback references.

### `GetSectionText`
```cpp
virtual FText GetSectionText() const override;
```
* **Specifiers:** C++ override; available under `WITH_EDITOR`
* **Parameters:** None.
* **Returns:** `FText::FromName(SectionName)`.
* **Behavior:** Provides the configured section display name to the developer-settings UI.

### `GetSectionDescription`
```cpp
virtual FText GetSectionDescription() const override;
```
* **Specifiers:** C++ override; available under `WITH_EDITOR`
* **Parameters:** None.
* **Returns:** The text `Configure loading screens when loading specific maps`.
* **Behavior:** Supplies the description displayed in the settings UI.

## Lifecycle & Usage Notes

This is a developer-settings object queried through `GetDefault<ULimenLoadingScreenSettings>()`; it is not created per world. The subsystem copies the `LoadingScreens` map and `DefaultLoadingScreen` reference when it initializes, so changes made after that point are not automatically copied into the existing subsystem/backend. The backend assets themselves are soft references and are synchronously loaded when a transition selects them.

`bDisplayLoadingScreenInEditor` is present only in editor-only data and its creation check is compiled under `WITH_EDITOR`. Dedicated servers and commandlets are separately excluded by the subsystem regardless of this setting.

## Related
* [Loading Screens System](limen-level-transitions-system-loading-screen.md)
* [Loading Screen Quick Start](limen-level-transitions-quickstart-loading-screen.md)
* [Level Transition Subsystem API](limen-level-transitions-api-ulimen-level-transition-subsystem.md)
* [Loading Screen Parameters API](limen-level-transitions-api-ulimen-loading-screen-parameters.md)