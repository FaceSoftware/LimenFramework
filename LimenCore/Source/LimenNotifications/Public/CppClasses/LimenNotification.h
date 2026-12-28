// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "LimenNotification.generated.h"


/**
 * @brief Dummy placeholder class that exists only so UHT can generate the LimenNotification header.
 * @note Contains no runtime functionality; the real notification data lives in FNotificationParams and FLimenNotification.
 */
UCLASS(Abstract, NotBlueprintable, NotBlueprintable, Hidden)
class ULimenNotification : public UObject
{
	GENERATED_BODY()

public:
	
};


/**
 * @brief Plain-data parameters describing a single notification.
 */
USTRUCT(BlueprintType)
struct LIMENNOTIFICATIONS_API FNotificationParams
{
	GENERATED_BODY()

	/** @brief Whether to use a custom display time instead of the component default. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bUseCustomDisplayTime = false;
	
	/** @brief Time in seconds the notification should remain visible. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float DisplayTime = 3.f;
	
	/** @brief Title text of the notification. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText NotificationTitle = FText();
	
	/** @brief Body text of the notification. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText NotificationMessage = FText();
};

/**
 * @brief Non-reflective wrapper around FNotificationParams used by the notification queue.
 * Provides value semantics and equality comparison based on title and message content.
 */
class LIMENNOTIFICATIONS_API FLimenNotification
{
public:
	/** @brief Default constructor; leaves parameters at their defaults. */
	FLimenNotification() = default;
	/** @brief Constructs a notification from the given parameters. */
	explicit FLimenNotification(const FNotificationParams& InNotificationParams);
	/** @brief Destructor. */
	~FLimenNotification();
	
	/** @brief Returns whether this notification uses a custom display time. */
	bool UseCustomDisplayTime() const;
	/** @brief Returns the display time in seconds. */
	float GetDisplayTime() const;
	/** @brief Returns the notification title text. */
	const FText& GetNotificationTitle() const;
	/** @brief Returns the notification body text. */
	const FText& GetNotificationMessage() const;

	/**
	 * @brief Compares two notifications by their title and message content.
	 * @param Other Notification to compare against.
	 * @return True if both notifications have equal title and message text.
	 */
	bool operator==(const FLimenNotification* Other) const;

	/** @brief Converts this notification back into its parameter struct. */
	explicit operator FNotificationParams() const;
	/** @brief Returns a const reference to the underlying parameters. */
	const FNotificationParams& GetParameters() const;

private:
	/** @brief The stored notification parameters. */
	FNotificationParams Params;

};
