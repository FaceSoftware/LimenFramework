# FLimenSkipInputProcessor

 | |
 :--- | :--- |
 **Module** | `LimenLevelTransitions` |
 **Header** | `#include "Objects/LimenLoadingScreenLiaison.h"` |
 **Inherits** | `IInputProcessor` |
 **Reflection** | Plain C++ (no module export macro) |

## Purpose & Role

`FLimenSkipInputProcessor` is a small Slate input processor that turns configured key presses and mouse-button presses into a callback. It is shared by the supplied loading-screen liaisons to request dismissal without coupling input detection to either presentation backend. It does not own the loading-screen state machine: the callback's backend decides whether the request is valid at that point in the transition.

Although declared in a public header, this class has no `LIMENLEVELTRANSITIONS_API` annotation. It is an implementation helper for the module's backends, not an exported cross-module extension point.

An empty dismissal-key set matches any non-repeat key or mouse-button press. A non-empty set matches only its keys. The Lyra-like liaison wraps this processor inside a separate input preprocessor that also swallows input while the screen is displayed; this class itself only reports whether it handled a matching press.

## Properties

This class declares no public or protected data members. Its private key set and callback hold the matching policy and action supplied to the constructor.

## Functions

### `FLimenSkipInputProcessor`
```cpp
explicit FLimenSkipInputProcessor(TSet<FKey> InKeysToDismiss, TFunction<void()> InOnSkipRequested);
```
* **Specifiers:** C++ only
* **Parameters:** `InKeysToDismiss` — keys that may request dismissal; an empty set means any key or mouse button. `InOnSkipRequested` — callback invoked when a matching non-repeat press is processed.
* **Returns:** None.
* **Behavior:** Moves both arguments into the processor's private state.

### `Tick`
```cpp
virtual void Tick(const float DeltaTime, FSlateApplication& SlateApp, TSharedRef<ICursor> Cursor) override;
```
* **Specifiers:** C++ override
* **Parameters:** `DeltaTime`, `SlateApp`, and `Cursor` — Slate tick context; unused by this implementation.
* **Returns:** None.
* **Behavior:** Does nothing. This processor reacts to key and mouse-button events only.

### `HandleKeyDownEvent`
```cpp
virtual bool HandleKeyDownEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent) override;
```
* **Specifiers:** C++ override
* **Parameters:** `SlateApp` — Slate application dispatching the event; `InKeyEvent` — key-down event to inspect.
* **Returns:** For a non-repeat event, returns whether its key matched and the callback was invoked. For a repeat event, returns the result of `IInputProcessor::HandleKeyDownEvent`.
* **Behavior:** Ignores key-repeat presses for dismissal. Otherwise passes the event's key to the shared key-matching helper.

### `HandleMouseButtonDownEvent`
```cpp
virtual bool HandleMouseButtonDownEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override;
```
* **Specifiers:** C++ override
* **Parameters:** `SlateApp` — Slate application dispatching the event; `MouseEvent` — mouse-button event whose effecting button is checked.
* **Returns:** For a non-repeat event, returns whether its button matched and the callback was invoked. For a repeat event, returns the result of `IInputProcessor::HandleMouseButtonDownEvent`.
* **Behavior:** Ignores mouse-button repeat events and otherwise passes the effecting button to the shared key-matching helper.

### `GetDebugName`
```cpp
virtual const TCHAR* GetDebugName() const override;
```
* **Specifiers:** C++ override; inline in the header
* **Parameters:** None.
* **Returns:** The constant string `FLimenSkipInputProcessor`.
* **Behavior:** Supplies the processor's debug name to Slate.

### `ProcessKey`
```cpp
bool ProcessKey(const FKey& InKey);
```
* **Specifiers:** C++ only; private helper
* **Parameters:** `InKey` — key or mouse button being tested.
* **Returns:** `true` if the configured set is empty or contains the key and a callback is present; otherwise `false`.
* **Behavior:** Invokes `OnSkipRequested` only when both the key policy matches and the stored callback is callable. A matching key with an empty callback is not reported as handled.

## Delegates & Events

This class declares no delegates or reflected events. It invokes the constructor-supplied `TFunction<void()>` callback when a matching input is processed.

## Lifecycle & Usage Notes

The liaison creates and registers this processor while a loading-screen transition can accept dismissal, then unregisters it when input blocking ends or MoviePlayer playback finishes. A backend can ignore a callback while loading work remains; the processor itself does not impose that timing rule. Key repeats never request a skip, and an empty key set deliberately broadens the match to any key or mouse button.

The callback is stored by value, but any references captured by the callable must remain valid for as long as Slate may invoke it. Use this type through the liaison lifecycle rather than registering an independent instance without arranging its removal.

## Related
* [Loading Screens System](limen-level-transitions-system-loading-screen.md)
* [Loading Screen Quick Start](limen-level-transitions-quickstart-loading-screen.md)
* [Loading Screen Liaison API](limen-level-transitions-api-ulimen-loading-screen-liaison.md)
* [Loading Screen Parameters API](limen-level-transitions-api-ulimen-loading-screen-parameters.md)