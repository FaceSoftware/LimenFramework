# ALimenNote

 | |
 :--- | :--- |
 **Module** | `LimenNotes` |
 **Header** | `#include "Items/LimenNote.h"` |
 **Inherits** | `ALimenItemBase` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ALimenNote` is an interactable world item that carries the text intended to be read as a note. The instance owns its `NoteText`, and callers can read it from a spawned actor without coupling the note data to a particular presentation widget or read-state workflow.

The class also provides a static lookup that reads the text from a note class's class-default object. This lets code inspect configured note text without spawning the actor. The class suppresses creation of the `ItemImageSceneCapture` default subobject through its superclass initializer; it does not implement note display, collection, or persistence.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `NoteText` | `FText` | Default-constructed empty text | `EditAnywhere, BlueprintReadOnly, Category = "Limen"` | Text associated with this note instance. The instance getter returns this member by const reference; the static getter reads the corresponding value from a class default object. |

## Functions

### `GetNoteText(const TSubclassOf<ALimenNote>& Class)`
```cpp
static FText GetNoteText(const TSubclassOf<ALimenNote>& Class);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category = "Limen|Interaction|Notes", BlueprintPure)`
* **Parameters:**
  * `Class` — A note class whose class-default object supplies the text. An unset class is accepted.
* **Returns:** The class-default note's text, or `FText::GetEmpty()` when `Class` is unset.
* **Behavior:** If `Class` is valid, obtains its `ALimenNote` class-default object and returns the value from that object's instance getter. It does not spawn an actor.

### `ALimenNote(const FObjectInitializer& ObjectInitializer)`
```cpp
explicit ALimenNote(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
```
* **Specifiers:** `C++ only`
* **Parameters:**
  * `ObjectInitializer` — Unreal's actor object initializer; the declaration supplies `FObjectInitializer::Get()` as its default argument.
* **Returns:** No value; constructs the actor.
* **Behavior:** Passes an initializer configured with `DoNotCreateDefaultSubobject(TEXT("ItemImageSceneCapture"))` to `ALimenItemBase`, preventing that named default subobject from being created for this actor.

### `GetNoteText() const`
```cpp
const FText& GetNoteText() const;
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** A const reference to this actor's `NoteText` member.
* **Behavior:** Returns the instance's stored text without changing it.

## Lifecycle & Usage Notes

`NoteText` is instance state, while the static overload reads the class-default object's configured value. Use the static overload when only a class is available and the instance overload when you already have a note actor. The instance getter returns a reference, so keep its use within the lifetime of the actor that owns the property.

```cpp
FText GetClassNoteText(TSubclassOf<ALimenNote> NoteClass)
{
    return ALimenNote::GetNoteText(NoteClass);
}

const FText& GetActorNoteText(const ALimenNote& Note)
{
    return Note.GetNoteText();
}
```

## Related
* [Parent System](limen-notes-system-note-item.md)
* [Quick Start](limen-notes-quickstart-note-item.md)