# Replication Helpers

## Prerequisites

- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"LimenCore"` to `PublicDependencyModuleNames` (or `PrivateDependencyModuleNames`) in your target's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "LimenCore" });
  ```
- **Other modules:** `Core`, `CoreUObject`, `Engine`. Add `NetCore` if you use `DECLARE_STRUCT_OPS_TYPE_TRAITS` with a fast array.

## Minimal C++ Integration

The example is a replicated counter object owned by an actor, with client-side prediction. Replace `MYGAME_API` with your module's export macro.

### 1. Include the Required Headers

```cpp
#include "UObject/LimenReplicatedUObject.h"
#include "Engine/Engine.h" // needed by Utils/LimenUtils.h, which the next header includes
#include "Utils/LimenReplicationUtils.h"
```

### 2. Core Usage

<tabs>
<tab title="ChargeObject.h">

```cpp
#pragma once

#include "CoreMinimal.h"
#include "UObject/LimenReplicatedUObject.h"
#include "ChargeObject.generated.h"

UCLASS()
class MYGAME_API UChargeObject : public ULimenReplicatedUObject
{
	GENERATED_BODY()

public:
	void AddCharge(int32 Amount);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	void ApplyCharge(int32 Amount);

	UFUNCTION(Server, Reliable)
	void ServerAddCharge(int32 Amount);

	UPROPERTY(Replicated)
	int32 Charge = 0;
};
```

</tab>
<tab title="ChargeObject.cpp">

```cpp
#include "ChargeObject.h"

#include "Engine/Engine.h"
#include "GameFramework/Actor.h"
#include "Net/UnrealNetwork.h"
#include "Utils/LimenReplicationUtils.h"

void UChargeObject::AddCharge(const int32 Amount)
{
	NETWORK_PREDICTION(ApplyCharge(Amount), ServerAddCharge(Amount))
}

void UChargeObject::ApplyCharge(const int32 Amount)
{
	Charge += Amount;
}

void UChargeObject::ServerAddCharge_Implementation(const int32 Amount)
{
	ApplyCharge(Amount);
}

void UChargeObject::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UChargeObject, Charge);
}
```

</tab>
<tab title="ChargeActor.h">

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChargeActor.generated.h"

class UChargeObject;

UCLASS()
class MYGAME_API AChargeActor : public AActor
{
	GENERATED_BODY()

public:
	AChargeActor();

	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(Replicated)
	TObjectPtr<UChargeObject> ChargeObject;
};
```

</tab>
<tab title="ChargeActor.cpp">

```cpp
#include "ChargeActor.h"

#include "ChargeObject.h"
#include "Net/UnrealNetwork.h"

AChargeActor::AChargeActor()
{
	bReplicates = true;
	bReplicateUsingRegisteredSubObjectList = true;
}

void AChargeActor::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority())
	{
		ChargeObject = NewObject<UChargeObject>(this);
		AddReplicatedSubObject(ChargeObject);
	}
}

void AChargeActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AChargeActor, ChargeObject);
}
```

</tab>
</tabs>

Prediction and server RPCs need an actor that has an owning connection and is `ROLE_AutonomousProxy` on that client, such as a possessed pawn. Setting a player controller as owner of another spawned actor provides the connection, but the actor normally stays a simulated proxy unless the server also calls `SetAutonomousProxy(true)`.

### Fast array traits

```cpp
#include "Network/LimenNetworkUtils.h"

// After the declaration of your FFastArraySerializer struct, which must implement NetDeltaSerialize:
DECLARE_STRUCT_OPS_TYPE_TRAITS(FMyInventoryArray)
```

## Verification

Run a listen server with one client, give the client an autonomous actor, and call `AddCharge` on that client. The local value changes immediately and the server's value changes when `ServerAddCharge` arrives. Running the console command `Log LogNet Verbose` helps diagnose dropped RPCs.

## Common Pitfalls

* **Simulated proxy:** `NETWORK_PREDICTION` does nothing there, with no warning.
* **Calling before replication:** on a client, `ChargeObject` is `nullptr` until the subobject arrives.
* **Outer matters:** `NewObject` with the transient package as outer leaves no proxy actor; RPCs then run locally.
* **Forgetting registration:** without `AddReplicatedSubObject` the object does not exist on clients and its properties and RPCs do not work.
* **Replicated overwrite:** the server's `Charge` eventually replaces the predicted client value.

## Next Steps

* [Architecture: Replication Helpers](limen-core-system-replication.md)
