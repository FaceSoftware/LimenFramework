// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/LimenWidget.h"
#include "LimenMenuWidget.generated.h"

/** Base menu widget associated with a player controller. */
UCLASS(Abstract, Blueprintable)
class LIMENWIDGETS_API ULimenMenuWidget : public ULimenWidget
{
	GENERATED_BODY()

public:
	/** Initializes the menu widget. */
	explicit ULimenMenuWidget(const FObjectInitializer& ObjectInitializer);
	
	/** Binds the menu to a player controller and notifies Blueprint listeners. */
	UFUNCTION(BlueprintCallable, Category="Limen|Menus|Player Controller")
	virtual void BindPlayerController(APlayerController* InPlayerController);

	/** Returns the bound player controller cast to the requested controller type. */
	template <typename T = APlayerController>
	T* GetBoundPlayerController() const
	{
		static_assert(TIsDerivedFrom<T, APlayerController>::Value);
		return CastChecked<T>(BoundPlayerController.Get(), ECastCheckedType::NullAllowed);
	}

protected:
	/** Player controller associated with this menu. */
	UPROPERTY(BlueprintReadOnly, Category="Limen|Menus|Player Controller")
	TObjectPtr<APlayerController> BoundPlayerController;
	
	/** Blueprint event called after a player controller is bound. */
	UFUNCTION(BlueprintNativeEvent, Category="Limen|Menus|Player Controller")
	void PlayerControllerBound(APlayerController* InPlayerController);
	virtual void PlayerControllerBound_Implementation(APlayerController* InPlayerController) {}
};
