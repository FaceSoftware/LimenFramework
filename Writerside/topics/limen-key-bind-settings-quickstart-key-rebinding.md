# Key Rebinding

## Prerequisites
- **Plugin:** `Limen` enabled in your `.uproject` or `.uplugin`, along with the plugins it requires.
- **Module Dependency:** Add these to your module's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] {
      "Core", "CoreUObject", "Engine", "EnhancedInput", "InputCore", "UMG",
      "LimenKeyBindSettings", "LimenModularSettings", "LimenModals",
      "LimenCore", "LimenWidgets", "LimenGameFramework"
  });
  ```
- **Required Setup:**
  1. Your player controller must derive from `ALimenPlayerControllerBase`.
  2. Set up the modals system from `LimenModals` so that it can display a timed modal.
  3. To have something to rebind, complete the [Key Bindings Quick Start](limen-key-bind-settings-quickstart-key-bindings.md).

<!-- TODO: verify the minimal dependency list and the configuration LimenModals needs -->

## Minimal C++ Integration

In Blueprint, use the **Rebind Key** node and handle **On Key Pressed** and **On Timeout**. The C++ equivalent is a small component that owns the pending action.

### 1. Include the Required Headers

`MyRebindComponent.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EnhancedActionKeyMapping.h"
#include "MyRebindComponent.generated.h"

class ALimenPlayerControllerBase;
class ULimenAsyncActionKeyRebind;
class ULimenKeyBind;

UCLASS()
class UMyRebindComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	void StartRebind(ALimenPlayerControllerBase* PlayerController, ULimenKeyBind* KeyBind);

private:
	/** Strong reference that keeps the action alive while it waits. */
	UPROPERTY()
	TObjectPtr<ULimenAsyncActionKeyRebind> PendingRebind;
	UPROPERTY()
	TObjectPtr<ULimenKeyBind> PendingKeyBind;

	UFUNCTION()
	void HandleKeyPressed(const FEnhancedActionKeyMapping& PressedKey);
	UFUNCTION()
	void HandleTimeout();
};
```

`MyRebindComponent.cpp`:

```cpp
#include "MyRebindComponent.h"

#include "AsyncActions/LimenAsyncActionKeyRebind.h"
#include "InputCoreTypes.h"
#include "PlayerController/LimenPlayerControllerBase.h"
#include "Settings/LimenKeyBind.h"
```

### 2. Core Usage
```cpp
void UMyRebindComponent::StartRebind(ALimenPlayerControllerBase* PlayerController, ULimenKeyBind* KeyBind)
{
	if (!PlayerController || !KeyBind || !KeyBind->CanEdit() || PendingRebind) return;

	PendingKeyBind = KeyBind;
	PendingRebind = ULimenAsyncActionKeyRebind::RebindKey(this, PlayerController, KeyBind->GetCurrentValue(), 5.f);
	PendingRebind->OnKeyPressed.AddDynamic(this, &UMyRebindComponent::HandleKeyPressed);
	PendingRebind->OnTimeout.AddDynamic(this, &UMyRebindComponent::HandleTimeout);
	PendingRebind->Activate();
}

void UMyRebindComponent::HandleKeyPressed(const FEnhancedActionKeyMapping& PressedKey)
{
	// Treat Escape as cancel; the action itself has no cancel key.
	if (PendingKeyBind && PressedKey.Key != EKeys::Escape)
	{
		PendingKeyBind->SetNewValue(PressedKey);
		// Apply and save through your settings flow.
	}

	PendingKeyBind = nullptr;
	PendingRebind = nullptr;
}

void UMyRebindComponent::HandleTimeout()
{
	PendingKeyBind = nullptr;
	PendingRebind = nullptr;
}
```

## Verification

* Calling `StartRebind` shows the **Rebind Key** modal with a countdown.
* Pressing a key closes the modal and calls `HandleKeyPressed`. `KeyBind->GetCurrentValue().Key` is then that key.
* Waiting five seconds closes the modal and calls `HandleTimeout`.
* Controller input and the previous input mode return afterwards.

## Common Pitfalls

* **Nothing happens:** `Activate()` was not called, or the controller is null.
* **Prompt disappears without a callback:** The action was garbage collected. Keep it in a `UPROPERTY`.
* **Countdown does not move:** The game is paused. A key press still completes the rebind, but the timeout does not advance.
* **Key does not take effect:** `SetNewValue` only stages the value. It still has to be applied.
* **Testing with Escape in the editor:** By default the editor uses `Escape` to stop Play In Editor.
* **`PlayerController/LimenPlayerControllerBase.h` not found:** Add `LimenGameFramework`, which this module does not re-export.

## Next Steps
* [Architecture: Key Rebinding](limen-key-bind-settings-system-key-rebinding.md)
* [`ULimenAsyncActionKeyRebind` API Reference](limen-key-bind-settings-api-ulimen-async-action-key-rebind.md)
* [Key Bindings](limen-key-bind-settings-quickstart-key-bindings.md)
