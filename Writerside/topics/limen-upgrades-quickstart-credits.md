# Credits

## Prerequisites
- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"LimenUpgrades"` to your `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "LimenUpgrades" });
  ```

## Minimal C++ Integration

This example gives each player a wallet on their `PlayerState`.

### 1. Include the Required Headers
```cpp
#include "Components/LimenCreditsComponent.h"
```

### 2. Core Usage

`MyPlayerState.h`

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "MyPlayerState.generated.h"

class ULimenCreditsComponent;

UCLASS()
class AMyPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	AMyPlayerState();

	virtual void PostInitializeComponents() override;

	/** Server only. */
	void AwardCredits(int64 Amount);

	/** Server only. */
	bool TrySpendCredits(int64 Amount);

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<ULimenCreditsComponent> Credits;

	UFUNCTION()
	void HandleCreditsUpdated(ULimenCreditsComponent* CreditsComponent, const FString NewCreditsString);
};
```

`MyPlayerState.cpp`

```cpp
#include "MyPlayerState.h"

#include "Components/LimenCreditsComponent.h"

AMyPlayerState::AMyPlayerState()
{
	Credits = CreateDefaultSubobject<ULimenCreditsComponent>(TEXT("Credits"));
}

void AMyPlayerState::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	// Bind early so a balance replicated before BeginPlay is not missed.
	Credits->OnCreditsUpdated.AddUniqueDynamic(this, &ThisClass::HandleCreditsUpdated);

	if (HasAuthority())
	{
		Credits->SetStartingCredits(1000);
	}
}

void AMyPlayerState::BeginPlay()
{
	Super::BeginPlay();

	// The component's BeginPlay does not broadcast, so publish the initial value on the server.
	if (HasAuthority())
	{
		HandleCreditsUpdated(Credits, Credits->GetCreditsString());
	}
}

void AMyPlayerState::AwardCredits(int64 Amount)
{
	// Amounts of zero or less are ignored by the component.
	if (HasAuthority())
	{
		Credits->DepositCredits(Amount);
	}
}

bool AMyPlayerState::TrySpendCredits(int64 Amount)
{
	return HasAuthority() && Credits->WithdrawCredits(Amount);
}

void AMyPlayerState::HandleCreditsUpdated(ULimenCreditsComponent* CreditsComponent, const FString NewCreditsString)
{
	UE_LOG(LogTemp, Log, TEXT("Credits: %s"), *NewCreditsString);
}
```

Assign `AMyPlayerState` (or a Blueprint child of it) as the **Player State Class** of your game mode.

## Verification

On the server or in standalone play:

1. The log shows `Credits: 1000` when the player state begins play.
2. `AwardCredits(250)` logs `Credits: 1250`.
3. `TrySpendCredits(5000)` returns `false` and logs nothing.
4. `TrySpendCredits(1250)` returns `true` and logs `Credits: 0`.

The automation test `Limen.Upgrades.Credits.Transactions` covers the component's transaction rules.

## Common Pitfalls

- **Calling a mutator on a client asserts.** `DepositCredits` and `WithdrawCredits` are `BlueprintCallable` but server only. Send a `Server` RPC from the client.
- **No initial broadcast on the server.** `BeginPlay` sets the balance silently.
- **Depositing before `BeginPlay` is lost.** On the server, `BeginPlay` assigns `StartingCredits` over the balance.
- **`SetStartingCredits` after `BeginPlay` has no effect** on the current balance.
- **Negative deposits do nothing.** Use `WithdrawCredits` to remove credits. A multiplier of `0` blocks all income.
- **`GetCredits()` is not exposed to Blueprint.** Blueprint can only read `GetCreditsString()`.

## Next Steps
* [Architecture: Credits](limen-upgrades-system-credits.md)
* [`ULimenCreditsComponent` API Reference](limen-upgrades-api-ulimen-credits-component.md)
* [Upgrades](limen-upgrades-quickstart-upgrades.md)
