// Copyright Face Software. All Rights Reserved.


#include "Components/LimenNotificationComponent.h"

#include "TimerManager.h"
#include "LogMacros/LimenLogMacros.h"
#include "CppClasses/LimenNotification.h"
#include "Engine/World.h"
#include "GameFramework/HUD.h"


ULimenNotificationComponent::ULimenNotificationComponent(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	PrimaryComponentTick.bCanEverTick = false;

	DefaultNotificationDisplayTime = 3.f;
	bIgnoreDuplicate = true;
	MaxConsecutiveNotifications = 6;

	PendingNotifications.Reserve(MaxConsecutiveNotifications);
	ActiveNotifications.Reserve(MaxConsecutiveNotifications);
}

void ULimenNotificationComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	bHasEndedPlay = true;
	if (UWorld* World = GetWorld())
	{
		for (auto& Notification : ActiveNotifications)
		{
			World->GetTimerManager().ClearTimer(Notification.Value);
		}
	}
	ActiveNotifications.Empty();
	PendingNotifications.Empty();
	
	Super::EndPlay(EndPlayReason);
}

void ULimenNotificationComponent::QueueNotification(const TSharedRef<const FLimenNotification>& InNotification)
{
	if (bHasEndedPlay)
	{
		return;
	}

	TryAssignPlayerController();
	
	if (bIgnoreDuplicate && IsNotificationDuplicate(InNotification))
	{
		LIMEN_LOG(LogLimenCore, Warning, this, TEXT("Ignoring duplicated notification. In queue: %d"), PendingNotifications.Num())
		return;
	}

	PendingNotifications.Push(InNotification);
	LIMEN_LOG(LogLimenCore, Log, this, TEXT("Queued new notification. Total queued (including this one): %d"), PendingNotifications.Num())

	if (ActiveNotifications.Num() < MaxConsecutiveNotifications)
	{
		DisplayNextNotification();
	}
}

void ULimenNotificationComponent::TryAssignPlayerController()
{
	const AHUD* OwnerHud = Cast<AHUD>(GetOwner());
	checkf(OwnerHud != nullptr, TEXT("Owner must be a AHUD derived class"));
	BoundPlayerController = OwnerHud->GetOwningPlayerController();

	if (!BoundPlayerController)
	{
		LIMEN_LOG(LogLimenCore, Warning, this,
		  TEXT("Could not find an owning player controller. Notifications are still queued and broadcast, but listeners that require a player controller may not display them."))
	}
}

void ULimenNotificationComponent::DisplayNextNotification()
{
	if (PendingNotifications.IsEmpty())
	{
		return;
	}
	
	TSharedRef<const FLimenNotification> Notification = PendingNotifications[0];
	PendingNotifications.RemoveAt(0);
	// Active entries are keyed by identity, so a repeated instance needs its own key to keep its own timer and slot.
	if (ActiveNotifications.Contains(Notification))
	{
		Notification = MakeShared<FLimenNotification>(*Notification);
	}
	ActiveNotifications.Add(Notification, FTimerHandle());	

	// Fall back to the component default when the notification's duration is invalid,
	// and finally to 3 seconds if that is also unusable.
	float DisplayTime = Notification->UseCustomDisplayTime()
		? Notification->GetDisplayTime()
		: DefaultNotificationDisplayTime;
	if (!FMath::IsFinite(DisplayTime) || DisplayTime <= 0.f)
	{
		DisplayTime = FMath::IsFinite(DefaultNotificationDisplayTime) && DefaultNotificationDisplayTime > 0.f
			? DefaultNotificationDisplayTime : 3.f;
	}

	const FTimerDelegate Delegate = FTimerDelegate::CreateUObject(this, &ThisClass::NotificationDisplayTimeReached, Notification);
	GetWorld()->GetTimerManager().SetTimer(ActiveNotifications[Notification], Delegate, DisplayTime, false);
	
	OnNewNotification.Broadcast(Notification->GetParameters());
}

void ULimenNotificationComponent::NotificationDisplayTimeReached(const TSharedRef<const FLimenNotification> Notification)
{
	ActiveNotifications.Remove(Notification);
	ActiveNotifications.CompactStable();
	DisplayNextNotification();
}

bool ULimenNotificationComponent::IsNotificationDuplicate(const TSharedRef<const FLimenNotification>& Test)
{
	const TSharedPtr<const FLimenNotification> TestPtr = Test.ToSharedPtr();
	
	for (const auto& Notification : PendingNotifications)
	{
		if (Test.Get() == Notification.ToSharedPtr().Get())
		{
			return true;
		}
	}
	for (const TTuple<TSharedRef<const FLimenNotification>, FTimerHandle>& Notification : ActiveNotifications)
	{
		if (Test.Get() == Notification.Key.ToSharedPtr().Get())
		{
			return true;
		}
	}

	return false;
}
