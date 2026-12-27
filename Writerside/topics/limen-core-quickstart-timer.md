# Timer

## Prerequisites

- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"LimenCore"` to `PublicDependencyModuleNames` (or `PrivateDependencyModuleNames`) in your target's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "LimenCore" });
  ```
  The examples also need `"Core"`, `"CoreUObject"`, `"Engine"`, and, for the behavior tree service, `"AIModule"`.
- **Required Setup:** For the service, a blackboard asset with a `Bool` key.

## Minimal C++ Integration

### 1. Include the Required Headers

```cpp
#include "Components/LimenTimerComponent.h"
#include "BTServices/BTService_Timer.h"
```

### 2. Core Usage

<tabs>
<tab title="Stopwatch component">

<code-block lang="cpp">
<![CDATA[
// RaceActor.h
#pragma once

#include "GameFramework/Actor.h"
#include "RaceActor.generated.h"

class ULimenTimerComponent;

UCLASS()
class ARaceActor : public AActor
{
    GENERATED_BODY()

public:
    ARaceActor();
    void Finish();

protected:
    virtual void BeginPlay() override;

private:
    UFUNCTION()
    void HandleStop(ULimenTimerComponent* Component);

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<ULimenTimerComponent> Timer;
};
]]>
</code-block>

<code-block lang="cpp">
<![CDATA[
// RaceActor.cpp
#include "RaceActor.h"
#include "Components/LimenTimerComponent.h"

ARaceActor::ARaceActor()
{
    bReplicates = true;
    Timer = CreateDefaultSubobject<ULimenTimerComponent>(TEXT("Timer"));
}

void ARaceActor::BeginPlay()
{
    Timer->OnStop.AddDynamic(this, &ARaceActor::HandleStop);

    Super::BeginPlay(); // The component resets itself here.

    if (HasAuthority())
    {
        Timer->StartTimer();
    }
}

void ARaceActor::Finish()
{
    if (HasAuthority() && Timer->IsTimerActive())
    {
        Timer->StopTimer();
    }
}

void ARaceActor::HandleStop(ULimenTimerComponent* Component)
{
    UE_LOG(LogTemp, Log, TEXT("Race time: %.2f s"), Component->GetCurrentTime().GetTotalSeconds());
}
]]>
</code-block>

</tab>
<tab title="Behavior tree service">

Subclass the service to set defaults and restrict `DoneKey` to bool keys. You can also use `Timer Service` directly in the behavior tree editor.

<code-block lang="cpp">
<![CDATA[
// BTService_AttackCooldown.h
#pragma once

#include "BTServices/BTService_Timer.h"
#include "BTService_AttackCooldown.generated.h"

UCLASS()
class UBTService_AttackCooldown : public UBTService_Timer
{
    GENERATED_BODY()

public:
    UBTService_AttackCooldown()
    {
        NodeName = TEXT("Attack Cooldown");
        Duration = 3.f;
        DoneKey.AddBoolFilter(this, GET_MEMBER_NAME_CHECKED(UBTService_AttackCooldown, DoneKey));
    }
};
]]>
</code-block>

Attach it to a composite or task node, then select the bool key as `DoneKey`.

</tab>
</tabs>

## Verification

* Calling `Finish()` on the server logs the race time. Clients receive `OnStop` through replication.
* For the service, watch the key in the AI debugger: it becomes `true` about three seconds after the branch becomes active, and `false` when the branch is left.

## Common Pitfalls

<warning>
<code>StartTimer</code>, <code>StopTimer</code>, and <code>ResetTimer</code> assert when called without authority.
</warning>

* Start the timer only after `Super::BeginPlay()`.
* Client-side elapsed time of a running timer depends on the client's local clock. Do not use it for authoritative results.
* Do not expect `bLoop` to pulse `DoneKey`. It stays `true` after the first expiry.
* The key reverts to `false` when the service's branch is exited.

## Next Steps

* [Architecture: Timer](limen-core-system-timer.md)
