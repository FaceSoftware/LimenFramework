# Core Utilities

## Prerequisites

- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"LimenCore"` to `PublicDependencyModuleNames` (or `PrivateDependencyModuleNames`) in your target's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "LimenCore" });
  ```
- **Other modules:** `Core`, `CoreUObject`, `Engine`.
- **Required Setup:** To use the plugin's `/LimenCore` shader path, install the plugin at `Plugins/LimenFramework/LimenCore` in your project.

## Minimal C++ Integration

Replace `MYGAME_API` with your module's export macro.

### 1. Include the Required Headers

```cpp
#include "BlueprintLibraries/LimenCoreStatics.h"
#include "LogMacros/LimenLogMacros.h"
#include "UObject/LimenSoftObjectPtr.h"

// Required before Utils/BlueprintUtils.h
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/Texture.h"
#include "Utils/BlueprintUtils.h"
```

### 2. Core Usage

<tabs>
<tab title="UtilityDemoActor.h">

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "UObject/LimenSoftObjectPtr.h"
#include "UtilityDemoActor.generated.h"

class UMaterialInterface;

UCLASS()
class MYGAME_API AUtilityDemoActor : public AActor
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere)
	TObjectPtr<UMaterialInterface> BaseMaterial;

	// Assign the asset in the Details panel.
	UPROPERTY(EditAnywhere)
	FLimenSoftObjectPtr TextureRef;
};
```

</tab>
<tab title="UtilityDemoActor.cpp">

```cpp
#include "UtilityDemoActor.h"

#include "BlueprintLibraries/LimenCoreStatics.h"
#include "LogMacros/LimenLogMacros.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/Texture.h"
#include "Utils/BlueprintUtils.h"

void AUtilityDemoActor::BeginPlay()
{
	Super::BeginPlay();

	// Logging
	LimenLog(this, TEXT("Demo started"));
	LimenLog(FString(TEXT("UtilityDemo")), TEXT("Static message"), ELogType::Warning, false);
	LIMEN_LOG(LogLimenCore, Log, this, TEXT("Time: %s"), *ULimenCoreStatics::GetCurrentTime().ToString());

	// Soft reference
	UTexture* Texture = TextureRef.LoadSynchronous<UTexture>();

	// Material parameters
	UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(BaseMaterial, this);

	const FName RoughnessName(TEXT("Roughness"));
	const FName TintName(TEXT("Tint"));
	const FName AlbedoName(TEXT("Albedo"));

	FLimenMaterialParameterList Parameters;
	Parameters << FLimenMaterialParameter(RoughnessName, 0.4f);
	Parameters << FLimenMaterialParameter(TintName, FLinearColor::Red);
	if (Texture)
	{
		Parameters << FLimenMaterialParameter(AlbedoName, Texture);
	}
	Parameters.ApplyTo(Material);
}
```

</tab>
</tabs>

### Post process method

Enable the override flag yourself; `ULimenCoreStatics` does not.

```cpp
#include "Engine/PostProcessVolume.h"
#include "Engine/Scene.h"

void UseLumen(APostProcessVolume* Volume)
{
	if (!Volume) { return; }

	Volume->Settings.bOverride_DynamicGlobalIlluminationMethod = true;
	ULimenCoreStatics::SetDynamicGlobalIlluminationMethod(Volume, EDynamicGlobalIlluminationMethod::Lumen);
}
```

### Asynchronous load

The owner of the struct must stay alive and the struct must not move until the load completes.

```cpp
TextureRef.LoadAsync<UTexture>([](UTexture* Loaded)
{
	// Use the argument: TextureRef.Get is not updated until this callback returns.
	UE_LOG(LogTemp, Log, TEXT("Loaded: %s"), Loaded ? *Loaded->GetName() : TEXT("none"));
});
```

## Verification

Place the actor in a level, assign `BaseMaterial` and `TextureRef`, and play. The Output Log shows `LogLimen` and `LogLimenCore` lines, and a green on-screen message `UtilityDemoActor: Demo started` appears in non-Shipping builds.

## Common Pitfalls

* **Null caller:** `LimenLog` and `LIMEN_LOG` dereference the object.
* **`STATIC_LIMEN_LOG`:** pass an `FString` as the function name.
* **Texture parameters:** the value must have the static type `UTexture*`; a `UTexture2D*` hits a `static_assert`.
* **`FLimenMaterialParameter::Get`:** does not compile; read the public `Scalar`, `Vector` or `Texture` members.
* **Temporary names:** pass a named `FName` when the second argument is a parameter type enum.
* **`GetCurrentDate`:** wrong suffix on the 11th, 12th and 13th.
* **Restart helpers:** calling them in Play In Editor closes the editor.
* **Level sequence helper:** do not use `CreateLevelSequencePlayerWithInstanceData`.

## Next Steps

* [Architecture: Core Utilities](limen-core-system-core-utilities.md)
