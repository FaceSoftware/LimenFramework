# Item Holding

## Prerequisites
- **Plugin:** `LimenInteraction` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"LimenInteraction"` to your target's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "LimenInteraction" });
  ```
- **Required Setup:** A skeletal mesh with a hand socket or bone (`hand_r` in the example), a replicated owner for the component (`ACharacter` in the example), and a replicated actor to hold. No Gameplay Tags, project settings or interface implementation are required.

## Minimal C++ Integration

### 1. Include the Required Headers
```cpp
#include "Components/LimenHoldComponent.h"
```

### 2. Core Usage

```cpp
// MyHolder.h
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "MyHolder.generated.h"

class ULimenHoldComponent;

UCLASS()
class AMyHolder : public ACharacter
{
	GENERATED_BODY()

public:
	AMyHolder();

	void Take(AActor* Item);
	void PutAway();

protected:
	virtual void BeginPlay() override;

private:
	void HandleItemChanged(AActor* OldActor, AActor* NewActor);
	
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<ULimenHoldComponent> Hands;
};
```

```cpp
// MyHolder.cpp
#include "MyHolder.h"

#include "Components/LimenHoldComponent.h"
#include "Components/SkeletalMeshComponent.h"

AMyHolder::AMyHolder()
{
	Hands = CreateDefaultSubobject<ULimenHoldComponent>(TEXT("Hands"));
}

void AMyHolder::BeginPlay()
{
	Super::BeginPlay();

	Hands->OnItemChanged.AddUObject(this, &AMyHolder::HandleItemChanged);

	// A value replicated before this binding will not be broadcast again.
	HandleItemChanged(nullptr, Hands->GetActor());
}

void AMyHolder::Take(AActor* Item)
{
	Hands->Hold(Item);
}

void AMyHolder::PutAway()
{
	Hands->StopHolding();
}

void AMyHolder::HandleItemChanged(AActor* OldActor, AActor* NewActor)
{
	// OldActor is what this machine held before the change, on the server and on clients.
	if (IsValid(OldActor) && OldActor != NewActor)
	{
		OldActor->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
		OldActor->SetActorEnableCollision(true);
	}

	if (NewActor)
	{
		NewActor->SetActorEnableCollision(false);
		NewActor->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, TEXT("hand_r"));
	}
}
```

## Verification

1. Call `Take(Item)` from the owning player. The item snaps to the hand on the server and on clients.
2. `Hands->IsHoldingSomething()` returns `true`.
3. Call `PutAway()`. The item detaches and stays where it was.

## Common Pitfalls

* **Expecting automatic attachment.** The component only stores the reference.
* **Binding late.** A value that replicated before you bound `OnItemChanged` is not broadcast again; read `GetActor()` after binding, as `BeginPlay` does above.
* **Expecting every intermediate change on clients.** Several server changes combined into one update produce a single notification from the client's previous actor to the latest one.
* **Non-replicated items.** Clients receive a null reference.
* **Calling from a non-owning client.** The server RPC is dropped.
* **Holding the same actor again.** `Hold` with the current actor changes nothing and broadcasts nothing.
* **Repeated `StopHolding`.** It broadcasts every time it is applied, so handlers must accept null actors.
* **Destroyed items.** Destroying the held actor sends no notification; call `StopHolding` first.

## Next Steps
* [Architecture: Item Holding](limen-interaction-system-item-holding.md)
* [`ULimenHoldComponent` API Reference](limen-interaction-api-ulimen-hold-component.md)
* [Module Overview](limen-interaction-module-overview.md)
