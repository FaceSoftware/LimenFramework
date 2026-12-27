# Exposure Sense

## Prerequisites

- **Plugin:** Enable `Limen` in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add these modules to your game module's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "LimenAI", "AIModule", "GameplayTasks", "Core", "CoreUObject", "Engine" });
  ```
- **Required Setup:** No Gameplay Tags, Data Assets, or INI entries. You need an AI controller that possesses a pawn, and level geometry that blocks the trace channel (`ECC_Visibility` by default).

## Minimal C++ Integration

The example assumes a game module named `MyGame`. The AI controller listens for exposure stimuli. The sense scans on its own, every `0.5` seconds by default. The controller also forces a scan when it possesses a pawn and offers a function to force one later.

### 1. Include the Required Headers

```cpp
#include "AISenses/LimenAISense_Exposure.h"
#include "AISenses/LimenAISenseConfig_Exposure.h"
```

### 2. Core Usage

`MyExposureAIController.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "Perception/AIPerceptionTypes.h"
#include "MyExposureAIController.generated.h"

UCLASS()
class MYGAME_API AMyExposureAIController : public AAIController
{
    GENERATED_BODY()

public:
    AMyExposureAIController();

    /** Forces a scan, for example after a wall was destroyed. */
    UFUNCTION(BlueprintCallable, Category = "AI")
    void RequestExposureScan();

protected:
    virtual void BeginPlay() override;
    virtual void OnPossess(APawn* InPawn) override;

private:
    UFUNCTION()
    void HandlePerception(AActor* Actor, FAIStimulus Stimulus);

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UAIPerceptionComponent> ExposurePerception;
};
```

`MyExposureAIController.cpp`:

```cpp
#include "MyExposureAIController.h"

#include "AISenses/LimenAISense_Exposure.h"
#include "AISenses/LimenAISenseConfig_Exposure.h"
#include "Perception/AIPerceptionComponent.h"

AMyExposureAIController::AMyExposureAIController()
{
    ExposurePerception = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("ExposurePerception"));
    ULimenAISenseConfig_Exposure* ExposureConfig =
        CreateDefaultSubobject<ULimenAISenseConfig_Exposure>(TEXT("ExposureConfig"));

    ExposurePerception->ConfigureSense(*ExposureConfig);
    SetPerceptionComponent(*ExposurePerception);
}

void AMyExposureAIController::BeginPlay()
{
    Super::BeginPlay();

    ExposurePerception->OnTargetPerceptionUpdated.AddDynamic(this, &AMyExposureAIController::HandlePerception);
}

void AMyExposureAIController::OnPossess(APawn* InPawn)
{
    Super::OnPossess(InPawn);

    // A listener without a pawn is skipped, so scan again now that there is one.
    RequestExposureScan();
}

void AMyExposureAIController::RequestExposureScan()
{
    if (const APawn* ControlledPawn = GetPawn())
    {
        // The location only has to be valid. It does not limit which listeners are scanned.
        ULimenAISense_Exposure::ReportCustomEvent(this, ControlledPawn->GetActorLocation());
    }
}

void AMyExposureAIController::HandlePerception(AActor* Actor, FAIStimulus Stimulus)
{
    if (Stimulus.Type != UAISense::GetSenseID<ULimenAISense_Exposure>())
    {
        return;
    }

    // Actor is this controller's own pawn. The stimulus location is the open point.
    UE_LOG(LogTemp, Log, TEXT("%s is exposed toward %s"),
        *GetNameSafe(Actor), *Stimulus.StimulusLocation.ToString());
}
```

To change the scan settings, create a Blueprint of the controller and edit the exposure entry under the perception component's senses: `ScanRadius`, `MinExposedDistance`, `RayCount`, `ScanInterval`, `TraceChannel`, and Max Age. Set `ScanInterval` to `0` to scan only when an event is reported.

## Verification

1. Set a character's **AI Controller Class** to `AMyExposureAIController` and place it in an open level.
2. Start Play In Editor. The Output Log shows at least one `... is exposed toward X=... Y=... Z=...` message.
3. Do not expect a new message for every periodic scan. The sense does not set its notify type, so the engine's default decides whether an unchanged "sensed" state calls the handler again.

<!-- TODO: verify at runtime how often OnTargetPerceptionUpdated fires for repeated successful scans on the target engine version -->

You can watch the stimuli with the Gameplay Debugger's perception view.

## Common Pitfalls

* **Reporting events on a timer.** Periodic scans are built in. Each event scans *all* listeners, so a timer on every AI multiplies the trace cost. Report events only when something has changed.
* **Late possession.** A listener without a pawn is skipped, and the sense can suspend. Report an event after possession, as the example does.
* **Zero interval.** With `ScanInterval` at zero or below, nothing is scanned until an event is reported.
* **Treating the actor as a target.** The perceived actor is the AI's own pawn. Code that attacks or chases any perceived actor must filter out this sense.
* **Expecting all directions.** The component keeps one exposure stimulus for the pawn, not one for each ray.
* **Stale results.** Nothing is sent when the space closes up. Set Max Age on the configuration.
* **Reporting too early.** An event reported before any perception component has set up the sense is dropped.
* **Invalid payloads.** `ReportCustomEvent` silently ignores invalid locations, invalid magnitudes, and an invalid context object.

## Next Steps

* [Architecture: Exposure Sense](limen-ai-system-exposure-sense.md)
* [`ULimenAISense_Exposure` API Reference](limen-ai-api-ulimen-aisense-exposure.md)
* [Module Overview](limen-ai-overview.md)
