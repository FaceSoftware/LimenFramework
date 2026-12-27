# Input Mapping Contexts

## Prerequisites
- **Plugin:** `Limen` enabled in your `.uproject` or `.uplugin`, along with the plugins it requires. `EnhancedInput` is one of them.
- **Module Dependency:** Add these to your module's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "LimenKeyBindSettings", "LimenModularSettings", "Core", "CoreUObject", "Engine", "EnhancedInput", "InputCore" });
  ```
- **Required Setup:**
  1. Create your Input Actions and Input Mapping Contexts.
  2. In **Project Settings**, open **Limen - Key Bind Settings** and enable the subsystem (`bUseSubsystem`).
  3. Add your player controller classes to `PlayerMappingContexts` and your pawn classes to `PawnMappingContexts`. Give every entry a context asset.
  4. Make Enhanced Input the project's default player input and input component classes.

The settings are stored in `Config/DefaultLimen.ini`. The entries look like this; the asset paths are examples:

```ini
[/Script/LimenKeyBindSettings.LimenKeyBindDeveloperSettings]
bUseSubsystem=True
PlayerMappingContexts=(("/Script/Engine.PlayerController", "/Game/Input/IMC_Controller.IMC_Controller"))
PawnMappingContexts=(("/Game/Blueprints/BP_Hero.BP_Hero_C", "/Game/Input/IMC_Hero.IMC_Hero"))
```

<!-- TODO: verify the INI text that Project Settings writes for these two maps and the inherited properties -->

## Minimal C++ Integration

No C++ is required to apply the contexts. You still bind your Input Actions in your controller or pawn as usual. The example below inspects the result and temporarily removes pawn input.

### 1. Include the Required Headers
```cpp
#include "Engine/LocalPlayer.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InputMappingContext.h"
#include "Subsystems/LimenInputBindingsLocalPlayerSubsystem.h"
#include "Subsystems/LimenKeyBindSubsystem.h"
```

### 2. Core Usage
```cpp
static void LogContext(const UEnhancedInputLocalPlayerSubsystem& InputSystem, const TCHAR* Label, const UInputMappingContext* Context)
{
	int32 Priority = INDEX_NONE;
	const bool bApplied = Context && InputSystem.HasMappingContext(Context, Priority);
	UE_LOG(LogTemp, Log, TEXT("%s context: %s, applied: %d, priority: %d"),
		Label, *GetNameSafe(Context), bApplied ? 1 : 0, Priority);
}

void LogLimenMappingContexts(const APlayerController* PlayerController)
{
	const ULocalPlayer* LocalPlayer = PlayerController ? PlayerController->GetLocalPlayer() : nullptr;
	if (!LocalPlayer) return;

	const ULimenKeyBindSubsystem* KeyBinds = LocalPlayer->GetSubsystem<ULimenKeyBindSubsystem>();
	const UEnhancedInputLocalPlayerSubsystem* InputSystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();
	if (!KeyBinds || !InputSystem) return;

	const APawn* Pawn = PlayerController->GetPawn();
	LogContext(*InputSystem, TEXT("Controller"), KeyBinds->GetPlayerInputMappingContext(PlayerController));
	LogContext(*InputSystem, TEXT("Pawn"), KeyBinds->GetPawnInputMappingContext(Pawn));
}

void SetPawnInputEnabled(const APlayerController* PlayerController, const bool bEnabled)
{
	const ULocalPlayer* LocalPlayer = PlayerController ? PlayerController->GetLocalPlayer() : nullptr;
	if (!LocalPlayer) return;

	if (auto* Bindings = LocalPlayer->GetSubsystem<ULimenInputBindingsLocalPlayerSubsystem>())
	{
		if (bEnabled)
		{
			Bindings->AddPawnMappingContext();
		}
		else
		{
			Bindings->RemovePawnMappingContext();
		}
	}
}
```

## Verification

* Call `LogLimenMappingContexts` after the pawn is possessed. With both entries configured, the controller context has priority `1` and the pawn context has priority `0`.
* The logged object names belong to the runtime copies, not to your assets.
* The console command `showdebug enhancedinput` lists the applied contexts.
* After `SetPawnInputEnabled(PlayerController, false)`, the pawn context reports `applied: 0`.

## Common Pitfalls

* **Nothing is applied:** Check `bUseSubsystem`, and check that the class keys match the running classes or their parents.
* **`Failed to load mapping context` in the log:** A map entry has no context asset, or the asset was moved or left out of the cooked build. The entry is skipped.
* **Added twice:** Do not also add the source assets in your controller or pawn. They are different objects from the runtime copies, so both would be active.
* **Pawn context stays applied:** The previous pawn was already invalid when the change arrived.
* **Comparing with assets:** A lookup never returns the source asset. Compare actions and keys instead of context pointers.

## Next Steps
* [Architecture: Input Mapping Contexts](limen-key-bind-settings-system-mapping-contexts.md)
* [`ULimenKeyBindSubsystem` API Reference](limen-key-bind-settings-api-ulimen-key-bind-subsystem.md)
* [Key Bindings](limen-key-bind-settings-quickstart-key-bindings.md)
