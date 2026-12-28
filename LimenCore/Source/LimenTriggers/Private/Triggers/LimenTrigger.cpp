// Copyright Face Software. All Rights Reserved.


#include "Triggers/LimenTrigger.h"

#include "TimerManager.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "LogMacros/LimenLogMacros.h"


ALimenTrigger::ALimenTrigger()
{
	PrimaryActorTick.bCanEverTick = true;
	bGenerateOverlapEventsDuringLevelStreaming = true;

	CollisionComponent = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerArea"));
	CollisionComponent->SetGenerateOverlapEvents(true);
	CollisionComponent->SetNotifyRigidBodyCollision(true);

	RootComponent = CollisionComponent;
}

void ALimenTrigger::BeginPlay()
{
	Super::BeginPlay();

	if (!CollisionComponent)
	{
		return;
	}
	
	CollisionComponent->OnComponentBeginOverlap.AddUniqueDynamic(this, &ThisClass::ComponentBeginOverlap);
	CollisionComponent->OnComponentEndOverlap.AddUniqueDynamic(this, &ThisClass::ComponentEndOverlap);
	CollisionComponent->OnComponentHit.AddUniqueDynamic(this, &ThisClass::ComponentHit);
}

void ALimenTrigger::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (CollisionComponent)
	{
		CollisionComponent->OnComponentBeginOverlap.RemoveDynamic(this, &ThisClass::ComponentBeginOverlap);
		CollisionComponent->OnComponentEndOverlap.RemoveDynamic(this, &ThisClass::ComponentEndOverlap);
		CollisionComponent->OnComponentHit.RemoveDynamic(this, &ThisClass::ComponentHit);
	}
	Super::EndPlay(EndPlayReason);
}

void ALimenTrigger::ComponentBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                          UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
                                          const FHitResult& SweepResult)
{
	LIMEN_LOG(LogLimenCore, Log, this, TEXT("Triggered: OnBeginOverlap"))
}

void ALimenTrigger::ComponentEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                        UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	LIMEN_LOG(LogLimenCore, Log, this, TEXT("Triggered: OnEndOverlap"))
}

void ALimenTrigger::ComponentHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
                                 FVector NormalImpulse, const FHitResult& Hit)
{
	LIMEN_LOG(LogLimenCore, Log, this, TEXT("Triggered: OnHit"))
}
