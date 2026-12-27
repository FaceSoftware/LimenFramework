# Command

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
#include "Components/LimenCommandComponent.h"
```

### 2. Core Usage

<code-block lang="cpp">
<![CDATA[
// GateActor.h
#pragma once

#include "GameFramework/Actor.h"
#include "GateActor.generated.h"

class ULimenCommandComponent;

UCLASS()
class AGateActor : public AActor
{
    GENERATED_BODY()

public:
    AGateActor();

protected:
    virtual void BeginPlay() override;

private:
    UFUNCTION()
    void HandleCommand(const FName& Command, const TArray<FName>& Args, UObject* Requestor);

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<ULimenCommandComponent> Commands;
};
]]>
</code-block>

<code-block lang="cpp">
<![CDATA[
// GateActor.cpp
#include "GateActor.h"
#include "Components/LimenCommandComponent.h"

AGateActor::AGateActor()
{
    Commands = CreateDefaultSubobject<ULimenCommandComponent>(TEXT("Commands"));
}

void AGateActor::BeginPlay()
{
    Super::BeginPlay();

    Commands->OnCommandRequested.AddDynamic(this, &AGateActor::HandleCommand);

    // Single argument (C++ only).
    Commands->ExecuteCommand(TEXT("Open"), FName(TEXT("North")), this);

    // Argument list.
    Commands->ExecuteCommand(TEXT("Open"), TArray<FName>{ TEXT("North"), TEXT("South") }, this);
}

void AGateActor::HandleCommand(const FName& Command, const TArray<FName>& Args, UObject* Requestor)
{
    if (Command == TEXT("Open"))
    {
        UE_LOG(LogTemp, Log, TEXT("Open requested with %d argument(s) by %s"),
            Args.Num(), *GetNameSafe(Requestor));
    }
}
]]>
</code-block>

## Verification

Play with a `AGateActor` in the level. The log shows one line with 1 argument and one with 2 arguments.

## Common Pitfalls

* The handler must be a `UFUNCTION()` with the exact delegate signature.
* A deactivated component drops commands silently.
* Commands are not replicated.
* Bind before you send. Commands are not stored for later listeners.

## Next Steps

* [Architecture: Command](limen-core-system-command.md)
