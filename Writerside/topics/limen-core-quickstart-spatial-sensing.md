# Spatial Sensing

## Prerequisites

- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"LimenCore"` to `PublicDependencyModuleNames` (or `PrivateDependencyModuleNames`) in your target's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "LimenCore" });
  ```
  The example also needs `Core`, `CoreUObject` and `Engine`.

## Minimal C++ Integration

### 1. Include the Required Headers

```cpp
#include "Components/LimenConeTraceComponent.h"
#include "Components/LimenFastScreenVisibilityChecker.h"
```

### 2. Core Usage

`SensorActor.h` (replace `MYGAME_API` with your module's macro):

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SensorActor.generated.h"

class ULimenConeTraceComponent;
class ULimenFastScreenVisibilityChecker;

UCLASS()
class MYGAME_API ASensorActor : public AActor
{
	GENERATED_BODY()

public:
	ASensorActor();

	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<ULimenConeTraceComponent> Cone;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<ULimenFastScreenVisibilityChecker> Visibility;

	/** Assign in the level. */
	UPROPERTY(EditInstanceOnly)
	TObjectPtr<AActor> Target;

	UFUNCTION()
	void HandleCone(AActor* Actor, const bool bIsInside);

	void HandleVisibility(AActor* Actor, bool bIsVisible);
};
```

`SensorActor.cpp`:

```cpp
#include "SensorActor.h"

#include "Components/LimenConeTraceComponent.h"
#include "Components/LimenFastScreenVisibilityChecker.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"

ASensorActor::ASensorActor()
{
	// The cone uses the actor's location and forward vector, so a root component is needed.
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Cone = CreateDefaultSubobject<ULimenConeTraceComponent>(TEXT("Cone"));
	Visibility = CreateDefaultSubobject<ULimenFastScreenVisibilityChecker>(TEXT("Visibility"));
}

void ASensorActor::BeginPlay()
{
	Super::BeginPlay();

	if (!Target) { return; }

	// 60 degree full angle, 1500 cm range. Apex and orientation are not used by the component.
	Cone->SetConeData(FConeData::FromAngle(GetActorLocation(), GetActorQuat(), 60.f, 1500.f));
	Cone->OnConeCollisionUpdate.AddDynamic(this, &ASensorActor::HandleCone);
	Cone->AddActorToCheck(Target);
	Cone->Activate(true);

	Visibility->Activate();
	Visibility->OnVisibilityUpdated.AddUObject(this, &ASensorActor::HandleVisibility);
	Visibility->SetPlayerController(GetWorld()->GetFirstPlayerController());
	Visibility->StartTrackingActor(Target);
}

void ASensorActor::HandleCone(AActor* Actor, const bool bIsInside)
{
	UE_LOG(LogTemp, Log, TEXT("%s in cone: %d"), *GetNameSafe(Actor), bIsInside);
}

void ASensorActor::HandleVisibility(AActor* Actor, bool bIsVisible)
{
	UE_LOG(LogTemp, Log, TEXT("%s on screen: %d"), *GetNameSafe(Actor), bIsVisible);
}
```

## Verification

1. Place `ASensorActor` and a target with a collidable mesh in a level, then assign `Target`.
2. Make sure the target's mesh blocks the Visibility channel.
3. Start Play In Editor. Moving the target into and out of the 60 degree, 15 m area in front of the sensor logs `in cone: 1` and `in cone: 0`.
4. Looking toward and away from the target logs `on screen: 1` and `on screen: 0`.

No event is sent for the initial "outside" or "invisible" state.

## Common Pitfalls

* Forgetting to activate the cone component, or to set a valid cone, results in no events.
* The cone trace uses `ECC_WorldStatic` by default. Set `LineTraceCollisionChannel` in a Blueprint or class default if occluders use another response.
* Ignoring actors for cone traces must be done after `BeginPlay`.
* Do not call `IsVisible` for an actor you have not passed to `StartTrackingActor`; it asserts.
* Forgetting `SetPlayerController` means the visibility checker silently does nothing. In multiplayer, pick the intended local controller instead of the first one.
* Do not add tracked actors to the cone from inside `HandleCone`.

## Next Steps

* [Architecture: Spatial Sensing](limen-core-system-spatial-sensing.md)
