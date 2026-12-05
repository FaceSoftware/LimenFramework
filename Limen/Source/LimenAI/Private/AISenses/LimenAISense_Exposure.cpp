// Fill out your copyright notice in the Description page of Project Settings.


#include "AISenses/LimenAISense_Exposure.h"

#include "AISenses/LimenAISenseConfig_Exposure.h"
#include "AISenses/LimenAISenseEvent_Exposure.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AIPerceptionSystem.h"


void ULimenAISense_Exposure::ReportCustomEvent(UObject* WorldContextObject, const FVector& Location, const float Magnitude)
{
	if (!IsValid(WorldContextObject) || !FExposureSenseEvent(Location, Magnitude).IsValid())
	{
		return;
	}

	if (UAIPerceptionSystem* PerceptionSystem = UAIPerceptionSystem::GetCurrent(WorldContextObject))
	{
		PerceptionSystem->OnEvent(FExposureSenseEvent(Location, Magnitude)); 
	}
}

ULimenAISense_Exposure::ULimenAISense_Exposure()
{
}

void ULimenAISense_Exposure::RegisterWrappedEvent(UAISenseEvent& PerceptionEvent)
{
	// Super::RegisterWrappedEvent(PerceptionEvent);

	if (const auto* ExposureEvent = Cast<ULimenAISenseEvent_Exposure>(&PerceptionEvent))
	{
		RegisterEvent(ExposureEvent->GetExposureEvent());
	}
}

void ULimenAISense_Exposure::RegisterEvent(const FExposureSenseEvent& Event)
{
	if (Event.IsValid())
	{
		RegisteredEvents.Add(Event);
		RequestImmediateUpdate();
	}
}

float ULimenAISense_Exposure::Update()
{
	// return Super::Update();
	RegisteredEvents.Reset();
	
    if (UWorld* World = GetWorld())
    {
    	// Iterate through all AIs configured with this sense
	    for (auto& [Id, Listener] : *GetListeners())
	    {
	        if (!Listener.HasSense(GetSenseID())) { continue; }
	        if (!Listener.Listener.IsValid()) { continue; }

	        AActor* BodyActor = Listener.Listener->GetMutableBodyActor();
	        if (!IsValid(BodyActor) || BodyActor->GetWorld() != World) continue;

	        // Fetch this AI's sense config settings
	        const auto* Config = Listener.Listener->GetSenseConfig<ULimenAISenseConfig_Exposure>();
			if (!IsValid(Config)) continue;

	        const float Radius = Config->GetScanRadius();
	        const float MinDistance = Config->GetMinExposedDistance();
	        const int32 Rays = Config->GetRayCount();
    		
    		FVector EyesLocation;
    		FRotator EyesRotation;
    		BodyActor->GetActorEyesViewPoint(EyesLocation, EyesRotation);

	        const float AngleStep = 360.0f / FMath::Max(Rays, 1);

	        FCollisionQueryParams QueryParams;
	        QueryParams.AddIgnoredActor(BodyActor);

	        for (int32 i = 0; i < Rays; ++i)
	        {
	            float AngleRad = FMath::DegreesToRadians(i * AngleStep);
	            FVector DirectionVector(FMath::Cos(AngleRad), FMath::Sin(AngleRad), 0.0f);
	            FVector EndPos = EyesLocation + (DirectionVector * Radius);

	            FHitResult Hit;
	            bool bHit = World->LineTraceSingleByChannel(
	                Hit, 
	                EyesLocation, 
	                EndPos, 
	                Config->GetTraceChannel(),
	                QueryParams
	            );

	            const float UnblockedDistance = bHit ? Hit.Distance : Radius;

	            // If a ray travels further than our threshold, mark this angle as exposed
	            if (UnblockedDistance >= MinDistance)
	            {
	                FVector ExposedWorldPoint = bHit ? Hit.ImpactPoint : EndPos;

	                // Create stimulus where location = the exposed point in space
	                FAIStimulus Stimulus(*this, 1.0f, ExposedWorldPoint, Listener.CachedLocation);

	                // Register using the AI itself as the source
	                Listener.RegisterStimulus(BodyActor, Stimulus);
	            }
	        }
	    }
    	
    	return SuspendNextUpdate;
    }

    // Return time (in seconds) until the sense runs Update() again
    return SuspendNextUpdate;
}
