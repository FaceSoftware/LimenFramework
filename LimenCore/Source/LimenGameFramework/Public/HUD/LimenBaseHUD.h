// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/HUD.h"
#include "Widgets/LimenWidget.h"
#include "LimenBaseHUD.generated.h"


class ULimenMenuWidget;
class ULimenBaseHudWidget;


/** Declares convenience show, hide, visibility, and typed-getter methods for a HUD widget member. */
#define DECLARE_WIDGET_ACCESSORS(Type, WidgetVarName) \
	FORCEINLINE void Show##WidgetVarName() { ShowWidget_Internal(WidgetVarName.Get()); } \
	FORCEINLINE void Hide##WidgetVarName() { HideWidget_Internal(WidgetVarName.Get()); } \
	FORCEINLINE bool Is##WidgetVarName##Visible() const { return WidgetVarName && WidgetVarName->IsShowing(); } \
	template<typename T = ULimenWidget> \
	FORCEINLINE T* Get##WidgetVarName() const \
	{ \
		static_assert(TIsDerivedFrom<T, ULimenWidget>::IsDerived); \
		return Cast<T>(WidgetVarName.Get()); \
	} \


/** Abstract base HUD that manages gameplay and menu widgets and their visibility. Subclass it to set up widgets and defaults. */
UCLASS(Abstract, Blueprintable)
class LIMENGAMEFRAMEWORK_API ALimenBaseHUD : public AHUD
{
	GENERATED_BODY()
	
public:	
	/** Creates a HUD with widget management enabled during paused ticks. */
	ALimenBaseHUD();
	/** Shows the active widget when the engine requests the HUD to be shown. */
	virtual void ShowHUD() override;
	
	/** Hides the active widget. */
	virtual void HideHUD();
	/** Forces HUD widget visibility changes to be disabled or re-enabled. */
	void ForceHUDState(const bool bForce);
	/** Shows the currently active widget, if one is set. */
	void ShowActiveWidget();
	/** Hides the currently active widget, if one is set. */
	void HideActiveWidget();
	/** Recreates and initializes widgets for the specified player and pawn. */
	void UpdateWidgets(APlayerController* PlayerController, APawn* Pawn);
	/** Makes the specified gameplay widget current and displays it. */
	void ShowGameplayWidget(ULimenWidget* GameplayWidget);
	/** Hides and clears the current gameplay widget. */
	void HideCurrentGameplayWidget();
	
	/** Returns whether HUD visibility is currently forced off. */
	bool GetForcedHudState() const;
	/** Returns the active widget, if any. */
	virtual ULimenWidget* GetActiveWidget() const;
	/** Returns the live widgets currently tracked by this HUD. */
	virtual TArray<ULimenWidget*> GetWidgetList() const;
	/** Returns the internal weak-reference set of tracked widgets. */
	virtual const TSet<TWeakObjectPtr<ULimenWidget>>& GetWidgetListRef() const;
	/** Returns the current gameplay widget cast to the requested widget type. */
	template<typename T = ULimenWidget>
	T* GetCurrentGameplayWidget() const
	{
		static_assert(TIsDerivedFrom<T, ULimenWidget>::IsDerived);
		return Cast<T>(CurrentGameplayWidget.Get());
	}
	
protected:
	/** Weak reference to the widget currently treated as active. */
	TWeakObjectPtr<ULimenWidget> ActiveWidget;
	
	/** Destroys managed widgets when the HUD ends play. */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Removes tracked widgets and releases references. Overrides should release their strong pointers with CleanupWidget, then call Super. */
	virtual void DestroyWidgets();
	/** Hook for constructing this HUD's widgets. */
	virtual void InitializeWidgets();
	/** Hook called after HUD widgets have been initialized. */
	virtual void HudInitialized(APlayerController* PlayerController);
	/** Determines whether the specified widget may change visibility. */
	virtual bool CanSwitchWidgetVisibility(UWidget* InWidget) const;
	/** Shows a widget if visibility changes are currently permitted. */
	void ShowWidget_Internal(ULimenWidget* Widget);
	/** Hides a widget if visibility changes are currently permitted. */
	void HideWidget_Internal(ULimenWidget* Widget);
	/** Adds a valid widget to the tracked widget set. */
	virtual void AddWidgetToList(ULimenWidget* InWidget);
	/** Removes a widget from the tracked widget set. */
	virtual void RemoveWidgetFromList(ULimenWidget* InWidget);
	
	/** Creates, binds, tracks, and returns a HUD widget of the specified class. */
	template<typename T>
	T* CreateHudWidget(UClass* InWidgetClass)
	{
		static_assert(TIsDerivedFrom<T, ULimenBaseHudWidget>::IsDerived);
		if (InWidgetClass)
		{
			T* Widget = CreateWidget<T>(GetOwningPlayerController(), InWidgetClass);
			Widget->BindPlayerController(GetOwningPlayerController());
			AddWidgetToList(Widget);
			return Widget;
		}
		return nullptr;
	}
	/** Creates a HUD widget and keeps it alive with a strong pointer. */
	template<typename T>
	TStrongObjectPtr<T> CreateHudWidgetStrongPtr(UClass* InWidgetClass)
	{
		static_assert(TIsDerivedFrom<T, ULimenBaseHudWidget>::IsDerived);
		T* Widget = CreateHudWidget<T>(InWidgetClass);
		return TStrongObjectPtr<T>(Widget);
	}
	/** Synchronously loads and creates a HUD widget held by a strong pointer. */
	template<typename T>
	TStrongObjectPtr<T> CreateHudWidgetStrongPtr(const TSoftClassPtr<T>& InWidgetClass)
	{
		static_assert(TIsDerivedFrom<T, ULimenBaseHudWidget>::IsDerived);
		return TStrongObjectPtr(CreateHudWidget<T>(InWidgetClass.LoadSynchronous()));
	}
	/** Creates, binds, tracks, and returns a menu widget of the specified class. */
	template<typename T>
	T* CreateMenuWidget(UClass* InWidgetClass)
	{
		static_assert(TIsDerivedFrom<T, ULimenMenuWidget>::IsDerived);
		if (InWidgetClass)
		{
			T* Widget = CreateWidget<T>(GetOwningPlayerController(), InWidgetClass);
			Widget->BindPlayerController(GetOwningPlayerController());
			AddWidgetToList(Widget);
			return Widget;
		}
		return nullptr;
	}
	/** Creates a menu widget and keeps it alive with a strong pointer. */
	template<typename T>
	TStrongObjectPtr<T> CreateMenuWidgetStrongPtr(UClass* InWidgetClass)
	{
		static_assert(TIsDerivedFrom<T, ULimenMenuWidget>::IsDerived);
		return TStrongObjectPtr(CreateMenuWidget<T>(InWidgetClass));
	}
	/** Synchronously loads and creates a menu widget held by a strong pointer. */
	template<typename T>
	TStrongObjectPtr<T> CreateMenuWidgetStrongPtr(const TSoftClassPtr<T>& InWidgetClass)
	{
		static_assert(TIsDerivedFrom<T, ULimenMenuWidget>::IsDerived);
		return TStrongObjectPtr(CreateMenuWidget<T>(InWidgetClass.LoadSynchronous()));
	}
	/** Removes a widget from tracking and immediately removes it from its parent. */
	template<typename T>
	void CleanupWidget(T* InWidget)
	{
		static_assert(TIsDerivedFrom<T, ULimenWidget>::IsDerived);
		if (InWidget)
		{
			RemoveWidgetFromList(InWidget);
			InWidget->RemoveFromParent();
		}
	}
	/** Cleans up a strongly held widget and resets its pointer. */
	template<typename T>
	void CleanupWidget(TStrongObjectPtr<T>& InWidget)
	{
		static_assert(TIsDerivedFrom<T, ULimenWidget>::IsDerived);
		CleanupWidget(InWidget.Get());
		InWidget.Reset();
	}

private:
	/** Whether widgets have completed initialization for the current HUD setup. */
	uint8 bAreWidgetsInitialized : 1;
	/** Whether HUD visibility changes are currently forced off. */
	uint8 bForceHideHud : 1;
	
	/** Weak references to all widgets managed by this HUD. */
	TSet<TWeakObjectPtr<ULimenWidget>> WidgetList;
	/** Weak reference to the widget currently shown as gameplay UI. */
	TWeakObjectPtr<ULimenWidget> CurrentGameplayWidget;
};
