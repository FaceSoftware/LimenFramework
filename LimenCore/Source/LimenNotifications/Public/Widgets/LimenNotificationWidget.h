// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/LimenWidget.h"
#include "LimenNotificationWidget.generated.h"

/**
 * @brief Abstract base widget for displaying in-game notifications.
 * Holds the notification content (title, message, display time) and exposes it to Blueprint subclasses.
 */
UCLASS(Abstract, Blueprintable)
class LIMENNOTIFICATIONS_API ULimenNotificationWidget : public ULimenWidget
{
	GENERATED_BODY()

public:
	/** @brief Constructor; sets a high widget level so notifications render on top. */
	explicit ULimenNotificationWidget(const FObjectInitializer& ObjectInitializer);
	/** @brief Override that makes the widget hit-test invisible by default. */
	virtual void NativeConstruct() override;
	
	/**
	 * @brief Sets the notification content and notifies Blueprint implementors of the change.
	 * @param InDisplayTime Time in seconds the notification should remain visible.
	 * @param InNotificationTitle Title text to display.
	 * @param InNotificationMessage Body text to display.
	 */
	void SetNotificationParams(const float InDisplayTime, const FText& InNotificationTitle,
	                           const FText& InNotificationMessage);

protected:	
	/** @brief Animation played when the notification is shown/hidden; used to compute the delay time. */
	UPROPERTY(BlueprintReadWrite, Category="Limen|Gameplay|Notifications")
	TObjectPtr<UWidgetAnimation> WidgetAnimation;
	
	/** @brief Returns how long the notification should be displayed, in seconds. */
	UFUNCTION(BlueprintCallable, Category="Limen|Gameplay|Notifications")
	float GetDisplayTime() const;
	/** @brief Returns the notification title text. */
	UFUNCTION(BlueprintCallable, Category="Limen|Gameplay|Notifications", BlueprintPure)
	FText& GetNotificationTitle();
	/** @brief Returns the notification body text. */
	UFUNCTION(BlueprintCallable, Category="Limen|Gameplay|Notifications", BlueprintPure)
	FText& GetNotificationMessage();

	/**
	 * @brief Computes how long to wait before hiding a notification given its show/hide animations.
	 * @param InShowAnimation Animation played when showing the notification.
	 * @param InHideAnimation Animation played when hiding the notification.
	 * @param bIsPositive Set to true if the resulting delay is non-negative, false otherwise.
	 * @return The remaining display time after subtracting both animation durations.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Gameplay|Notifications|Helpers", BlueprintPure)
	double GetDelayTime(UWidgetAnimation* InShowAnimation, UWidgetAnimation* InHideAnimation, bool& bIsPositive) const;

	/**
	 * @brief Blueprint event fired when the notification parameters are updated.
	 * @param InDisplayTime Time in seconds the notification should remain visible.
	 * @param InNotificationTitle Title text to display.
	 * @param InNotificationMessage Body text to display.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category="Limen|Gameplay|Notifications")
	void NotificationParamsUpdated(const float InDisplayTime, const FText& InNotificationTitle, const FText& InNotificationMessage);
	
private:
	/** @brief Time in seconds the notification should remain visible. */
	UPROPERTY(BlueprintGetter=GetDisplayTime, Category="Limen|Notifications")
	float DisplayTime;
	/** @brief Title text of the current notification. */
	UPROPERTY(BlueprintGetter=GetNotificationTitle, Category="Limen|Notifications")
	FText NotificationTitle;
	/** @brief Body text of the current notification. */
	UPROPERTY(BlueprintGetter=GetNotificationMessage, Category="Limen|Notifications")
	FText NotificationMessage;

	/** @brief Timer handle used to hide the notification after its display time elapses. */
	FTimerHandle NotificationTimer;
};
