# Key Bindings

## Prerequisites
- **Plugin:** `Limen` enabled in your `.uproject` or `.uplugin`, along with the plugins it requires.
- **Module Dependency:** Add these to your module's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "LimenKeyBindSettings", "LimenModularSettings", "Core", "CoreUObject", "Engine", "EnhancedInput", "InputCore" });
  ```
- **Required Setup:**
  1. Complete the [Input Mapping Contexts Quick Start](limen-key-bind-settings-quickstart-mapping-contexts.md).
  2. On each Input Action a player may see, set **Player Mappable Key Settings** to `LimenPlayerMappableKeySettings`.
  3. Fill in a unique `Name`, a `DisplayName`, a `DisplayCategory`, and a `Description`.
  4. When one action has several keys, set each mapping to override the settings and give each a unique `Name`.
  5. To keep choices between editor sessions, enable `bEnableSavesInEditor`.

## Minimal C++ Integration

The examples show two ways to change a key:

* **Stage a setting value.** This is the persisted path. It takes effect when your settings flow applies it.
* **Change the live mapping.** This takes effect at once and is not saved.

### 1. Include the Required Headers
```cpp
#include "Engine/LocalPlayer.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Settings/LimenKeyBind.h"
#include "Subsystems/LimenKeyBindSubsystem.h"
#include "UObject/UObjectIterator.h"
```

### 2. Core Usage
```cpp
ULimenKeyBind* FindLimenKeyBind(const ULocalPlayer* LocalPlayer, const UInputAction* Action)
{
	const ULimenKeyBindSubsystem* KeyBinds = LocalPlayer ? LocalPlayer->GetSubsystem<ULimenKeyBindSubsystem>() : nullptr;
	if (!KeyBinds || !Action) return nullptr;

	for (TObjectIterator<ULimenKeyBind> It; It; ++It)
	{
		if (It->GetOuter() == KeyBinds && It->GetCurrentValue().Action == Action)
		{
			return *It;
		}
	}
	return nullptr;
}

// Persisted path: stage the value, then apply and save through your settings flow.
bool StageKey(ULimenKeyBind* KeyBind, const FKey NewKey)
{
	if (!KeyBind) return false;

	FEnhancedActionKeyMapping NewValue = KeyBind->GetCurrentValue();
	NewValue.Key = NewKey;
	return KeyBind->SetNewValue(NewValue);
}

// Session-only path: change the live mapping and rebuild.
bool SetLiveKey(const ULocalPlayer* LocalPlayer, const UInputAction* Action, const FKey NewKey)
{
	if (!LocalPlayer) return false;

	ULimenKeyBindSubsystem* KeyBinds = LocalPlayer->GetSubsystem<ULimenKeyBindSubsystem>();
	UEnhancedInputLocalPlayerSubsystem* InputSystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();
	if (!KeyBinds || !InputSystem) return false;

	const FEnhancedActionKeyMapping* LiveMapping = KeyBinds->FindActionKeyMappingByAction(Action);
	if (!LiveMapping) return false;

	FEnhancedActionKeyMapping Mapping = *LiveMapping;
	Mapping.Key = NewKey;
	if (!KeyBinds->SetActionKeyMappingByAction(Action, Mapping)) return false;

	InputSystem->RequestRebuildControlMappings(FModifyContextOptions(), EInputMappingRebuildType::RebuildWithFlush);
	return true;
}

void LogKeyBindUpdates(const ULocalPlayer* LocalPlayer)
{
	if (!LocalPlayer) return;

	if (ULimenKeyBindSubsystem* KeyBinds = LocalPlayer->GetSubsystem<ULimenKeyBindSubsystem>())
	{
		KeyBinds->OnKeyBindUpdate.AddLambda([](const FEnhancedActionKeyMapping& Mapping)
		{
			UE_LOG(LogTemp, Log, TEXT("%s is now %s"), *GetNameSafe(Mapping.Action.Get()), *Mapping.Key.ToString());
		});
	}
}
```

Applying and saving a setting are functions of the `LimenModularSettings` base classes, so they are not shown here.

`TObjectIterator` is used because it relies only on this module's API. For a settings menu, use the item accessors of the base subsystem instead.

<!-- TODO: verify the base-class accessor for added items and the apply and save functions, then add them to this example -->
<!-- TODO: verify that GetCurrentValue is populated after initialization when no saved data exists; FindLimenKeyBind depends on it -->

## Verification

* `StageKey` returns `true`, and `GetCurrentValue().Key` is the new key. The game still uses the old key until the setting is applied.
* After applying, the `LogKeyBindUpdates` line appears and the new key triggers the action.
* `SetLiveKey` changes the key at once. It does not log an update line.
* After saving and restarting, the applied key is restored.

## Common Pitfalls

* **No key-bind setting for an action:** The mapping is not player mappable, it uses a settings class other than `ULimenPlayerMappableKeySettings` (see the warning in the log), or `bUseSubsystem` is `false`.
* **`SetNewValue` returns `false`:** `bEditableInGame` is off, the base class blocks editing, the key is `EKeys::Invalid`, or the value has a different or null Input Action.
* **Triggers or modifiers lost after applying:** The value was built from scratch. Start from `GetCurrentValue()` and change only `Key`.
* **Duplicate delegate calls:** `LogKeyBindUpdates` adds a new lambda on every call. Call it once, or keep the handle and remove it.
* **Nothing is saved in PIE:** Check `bEnableSavesInEditor`.

## Next Steps
* [Architecture: Key Bindings](limen-key-bind-settings-system-key-bindings.md)
* [`ULimenKeyBind` API Reference](limen-key-bind-settings-api-ulimen-key-bind.md)
* [Key Rebinding](limen-key-bind-settings-quickstart-key-rebinding.md)
