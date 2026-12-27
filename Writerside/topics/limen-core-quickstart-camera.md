# Camera

## Prerequisites

- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"LimenCore"` to `PublicDependencyModuleNames` (or `PrivateDependencyModuleNames`) in your target's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "LimenCore" });
  ```
  The example also needs `"Core"`, `"CoreUObject"`, and `"Engine"`.

## Minimal C++ Integration

### 1. Include the Required Headers

```cpp
#include "Components/LimenCameraComponent.h"
```

### 2. Core Usage

The zoom settings are protected, so the example configures them in a component subclass. It also applies the zoom target to the FOV, which the base class does not do.

<code-block lang="cpp">
<![CDATA[
// HeroCamera.h
#pragma once

#include "Components/LimenCameraComponent.h"
#include "GameFramework/Character.h"
#include "HeroCamera.generated.h"

UCLASS()
class UHeroCameraComponent : public ULimenCameraComponent
{
    GENERATED_BODY()

public:
    UHeroCameraComponent();
};

UCLASS()
class AHeroCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    AHeroCharacter();

    /** Positive widens the view, negative zooms in. */
    void Zoom(float Steps);

protected:
    virtual void BeginPlay() override;

private:
    UFUNCTION()
    void HandleZoom(ULimenCameraComponent* CameraComponent, float Value);

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UHeroCameraComponent> Camera;
};
]]>
</code-block>

<code-block lang="cpp">
<![CDATA[
// HeroCamera.cpp
#include "HeroCamera.h"
#include "Components/CapsuleComponent.h"

UHeroCameraComponent::UHeroCameraComponent()
{
    bEnableZoom = true;
    CameraZoomRange = FFloatRange(60.f, 100.f);
    FirstPersonZoomRange = FFloatRange(60.f, 100.f);
    bUsePawnControlRotation = true; // Required for tilt and inertia.
    bEnableRotationInertia = true;
}

AHeroCharacter::AHeroCharacter()
{
    Camera = CreateDefaultSubobject<UHeroCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(GetCapsuleComponent());
    Camera->SetRelativeLocation(FVector(0.f, 0.f, 60.f));
}

void AHeroCharacter::BeginPlay()
{
    Super::BeginPlay();

    Camera->OnCameraZoomValueChanged.AddDynamic(this, &AHeroCharacter::HandleZoom);
}

void AHeroCharacter::Zoom(const float Steps)
{
    // With the default ZoomMultiplier of 0.1, 50 units equal 5 degrees.
    Camera->AddCameraZoom(Steps * 50.f);
}

void AHeroCharacter::HandleZoom(ULimenCameraComponent* CameraComponent, const float Value)
{
    CameraComponent->SetFieldOfView(Value);
}
]]>
</code-block>

## Verification

* Possess the character and turn quickly: the camera rolls and its rotation lags slightly.
* Call `Zoom(-1.f)`: the FOV narrows by 5 degrees and stops at 60.

## Common Pitfalls

* Without the delegate handler, zoom has no visible effect.
* Without `bUsePawnControlRotation = true`, there is no tilt or inertia.
* `SetCameraZoom(1.f)` means 100% of the upper bound, not a normalized position between the bounds.
* `SetDynamicDOFEnabled(true)` has no effect.
* `MaxCameraTilt` does not limit the tilt. Lower `TiltStrength` in the Details panel if it is too strong.

## Next Steps

* [Architecture: Camera](limen-core-system-camera.md)
