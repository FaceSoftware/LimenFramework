# Input Sensitivity

## Prerequisites
- **Plugin:** `Limen` enabled in your `.uproject` or `.uplugin`, along with the plugins it requires.
- **Module Dependency:** Add these to your module's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "LimenKeyBindSettings", "LimenModularSettings", "Core", "CoreUObject", "Engine", "EnhancedInput", "InputCore" });
  ```
- **Required Setup:**
  1. Complete the [Input Mapping Contexts Quick Start](limen-key-bind-settings-quickstart-mapping-contexts.md).
  2. In your pawn's mapping context, add a **Scalar** modifier to the mapping of your look action.
  3. Add your setting subclass to `SettingsList` in **Limen - Key Bind Settings**. For a game module named `MyGame`:
     ```ini
     [/Script/LimenKeyBindSettings.LimenKeyBindDeveloperSettings]
     bUseSubsystem=True
     +SettingsList=/Script/MyGame.LookSensitivitySetting
     ```

<!-- TODO: verify that Project Settings writes SettingsList in this form -->

## Minimal C++ Integration

The native class has no bound action, so create a subclass. `/Game/Input/IA_Look` is an example asset path.

### 1. Include the Required Headers

`LookSensitivitySetting.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenSensitivitySetting.h"
#include "LookSensitivitySetting.generated.h"

UCLASS()
class ULookSensitivitySetting : public ULimenSensitivitySetting
{
	GENERATED_BODY()

public:
	ULookSensitivitySetting();
};
```

`LookSensitivitySetting.cpp`:

```cpp
#include "LookSensitivitySetting.h"

#include "InputAction.h"
#include "UObject/ConstructorHelpers.h"
```

### 2. Core Usage
```cpp
ULookSensitivitySetting::ULookSensitivitySetting()
{
	static ConstructorHelpers::FObjectFinder<UInputAction> LookAction(TEXT("/Game/Input/IA_Look.IA_Look"));
	BoundInputAction = LookAction.Object;
	bInputActionBoundToPlayerController = false;

	DevelopmentName = TEXT("setting_look_sensitivity");
	DisplayName = NSLOCTEXT("MyGame", "LookSensitivity", "Look Sensitivity");
}
```

Changing and applying the value goes through the `LimenModularSettings` value setting API.

<!-- TODO: verify the ULimenValueSetting functions that change and apply a value, then add an example -->

## Verification

Call this function after the pawn is possessed. It logs the value that was written to the runtime mapping.

```cpp
#include "Engine/LocalPlayer.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Subsystems/LimenKeyBindSubsystem.h"

void LogSensitivity(const APlayerController* PlayerController, const UInputAction* Action)
{
	const ULocalPlayer* LocalPlayer = PlayerController ? PlayerController->GetLocalPlayer() : nullptr;
	const ULimenKeyBindSubsystem* KeyBinds = LocalPlayer ? LocalPlayer->GetSubsystem<ULimenKeyBindSubsystem>() : nullptr;
	if (!KeyBinds) return;

	const APawn* Pawn = PlayerController->GetPawn();
	const UInputMappingContext* Context = KeyBinds->GetPawnInputMappingContext(Pawn);
	if (!Context) return;

	for (const FEnhancedActionKeyMapping& Mapping : Context->GetMappings())
	{
		if (Mapping.Action != Action) continue;

		for (const UInputModifier* Modifier : Mapping.Modifiers)
		{
			if (const UInputModifierScalar* Scalar = Cast<UInputModifierScalar>(Modifier))
			{
				UE_LOG(LogTemp, Log, TEXT("%s scalar: %s"), *Mapping.Key.ToString(), *Scalar->Scalar.ToString());
			}
		}
	}
}
```

After the setting is applied with a value of `2`, the first matching mapping logs `2` on all three axes.

## Common Pitfalls

* **Value has no effect:** The modifier is on the Input Action instead of the mapping, or the action is in a different context.
* **Controller actions:** Set `bInputActionBoundToPlayerController` to `true` for actions in a controller context.
* **Inverted axis stops inverting:** The setting overwrites all axes. Put the inversion in a separate **Negate** modifier.
* **Only mouse or only gamepad changes:** Only the first mapping with a Scalar modifier is updated.
* **Assertion at startup:** `bUseSubsystem` is `false`.
* **Crash when the value is applied:** The mapping's modifier list has an empty entry. Remove it.
* **Asset path changed:** `FObjectFinder` uses a fixed path. Update it when you move the action.

## Next Steps
* [Architecture: Input Sensitivity](limen-key-bind-settings-system-input-sensitivity.md)
* [`ULimenSensitivitySetting` API Reference](limen-key-bind-settings-api-ulimen-sensitivity-setting.md)
* [Input Mapping Contexts](limen-key-bind-settings-quickstart-mapping-contexts.md)
