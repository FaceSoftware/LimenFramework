# Note Item

| |
:--- | :--- |
**Module** | `LimenNotes` |
**Entry Point** | `ALimenNote` |
**Dependencies** | `LimenInteraction` (`ALimenItemBase`), `Core`, `CoreUObject`, `Engine` |

## Overview & Problem Solved

`ALimenNote` is an item whose content is text, such as a letter or a sign. It adds two things to `ALimenItemBase`:

* A `NoteText` property, which can be set as a class default or on each placed instance.
* A way to read the text of a note **class** without spawning it. Use this when your game keeps only the class, for example in an inventory or a list of granted notes.

It also removes one thing: the `ItemImageSceneCapture` default subobject is not created for notes.

Use `ALimenNote` when you need a world item with text and will handle the presentation yourself. Use [Archive Collection](limen-archives-system-archive-collection.md) and [Archive Pickup](limen-archives-system-archive-pickup.md) when the game must remember what the player collected and read. `LimenNotes` does not depend on `LimenArchives`.

## Architecture & Key Components

The system is a single actor class. It has no subsystem, component, data asset, interface, or Gameplay Tag of its own.

Type | Role |
:--- | :--- |
`ALimenNote` | Holds the note text and exposes it. |
`ALimenItemBase` | External, from `LimenInteraction`. Base class that supplies the item behavior. |

<!-- TODO: link the API reference pages once they are written -->

Member | Access | Meaning |
:--- | :--- | :--- |
`NoteText` | Protected, `EditAnywhere`, `BlueprintReadOnly`, category `Limen` | The note's text. Empty by default. |
`GetNoteText()` | Public, `const`, C++ only | Returns a `const FText&` to this instance's `NoteText`. |
`GetNoteText(Class)` | Public, `static`, `BlueprintPure`, category `Limen\|Interaction\|Notes` | Returns a copy of the class default object's text, or empty text for a null class. |
`ALimenNote(ObjectInitializer)` | Public, `explicit` | Suppresses the `ItemImageSceneCapture` subobject. |

The header also forward-declares `ULimenNoteDataAsset`. Nothing in the module defines or uses that type.

## Lifecycle & Data Flow

### 1. Initialization

`FLimenNotesModule::StartupModule` is empty, so there is nothing to register.

The `ALimenNote` constructor passes `ObjectInitializer.DoNotCreateDefaultSubobject(TEXT("ItemImageSceneCapture"))` to `ALimenItemBase`. This applies to the class default object, to every instance, and to every subclass.

The class does not override `BeginPlay` or `Tick`. `NoteText` then follows normal Unreal property rules: a subclass default replaces the parent's, and a value edited on a placed instance replaces the class default for that actor.

### 2. Runtime Execution

There are two read paths.

Path | Call | Source of the text |
:--- | :--- | :--- |
Actor exists | `Note->GetNoteText()` | That actor's `NoteText`, including per-instance edits. |
Only the class is known | `ALimenNote::GetNoteText(NoteClass)` | `NoteText` on the class default object. |

The static function checks the class for null, takes its default object, and calls the instance function on it. It does not spawn an actor and needs no world.

The module does not override any interaction function and broadcasts no delegate. Interacting with a note does only what `ALimenItemBase` and your own code do.

<!-- TODO: verify in LimenInteraction what ALimenItemBase does on interaction, and which functions or delegates a project should use to open a note -->

### 3. Teardown

The class does not override `EndPlay` or `Destroyed`. It creates no timers, delegate bindings, or other handles.

## Decoupling & Extension Points

* **Content:** create a Blueprint or C++ subclass for each note and set **Note Text**, or set it on placed instances.
* **Runtime text:** `NoteText` is protected and there is no public setter. A C++ subclass can assign it and expose its own setter.
* **Presentation:** read the text from your own interaction handling or UI. The module does not reference any widget.
* **Virtual functions and events:** `ALimenNote` declares none. Neither `GetNoteText` overload is virtual.
* **Inherited hooks:** any extension points of `ALimenItemBase` remain available to subclasses.

## Limitations & Edge Cases

* **Class lookup ignores instance edits.** `GetNoteText(Class)` returns the class default even if a placed note of that class has different text.
* **Empty result is ambiguous.** A null class and a class with no text both return empty text.
* **Loaded classes only.** The static function takes a `TSubclassOf`. Load a soft class reference before calling it.
* **No replication.** `NoteText` is not a replicated property. A change made at runtime on the server does not reach clients.
* **No persistence.** `LimenSaveSystem` is listed in the `.Build.cs`, but no source file in the module includes it or saves note data. The same is true of `LimenCore`.
* **No item image capture.** Code that handles items generically must not assume that a note has the `ItemImageSceneCapture` subobject.
* **Blueprint access.** Blueprint can read **Note Text** but cannot set it.

<!-- TODO: verify that ALimenItemBase creates ItemImageSceneCapture with CreateOptionalDefaultSubobject (a required subobject cannot be suppressed) and null-checks it wherever it is used -->
<!-- TODO: verify the replication, save, and Blueprint subclassing behavior that ALimenNote inherits from ALimenItemBase -->

## Related

* [Quick Start: Note Item](limen-notes-quickstart-note-item.md)
* [Module Overview](limen-notes-overview.md)
