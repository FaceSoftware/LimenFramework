# Note Item

## Prerequisites
- **Plugin:** `LimenInteraction` enabled in your `.uproject` or `.uplugin`. It depends on `LimenCore` and `Niagara`.
- **Module Dependency:** Add `"LimenNotes"` to your module's `.Build.cs`, with `LimenInteraction`, which supplies the base class:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[]
  {
      "Core", "CoreUObject", "Engine",
      "LimenNotes", "LimenInteraction"
  });
  ```

The note class needs no Gameplay Tags, Project Settings, Data Assets, or INI entries of its own.

<!-- TODO: verify whether ALimenItemBase requires project settings, tags, or an interactor setup before a note can be interacted with -->

## Minimal C++ Integration

The example defines one note and reads its text in both supported ways.

### 1. Include the Required Headers
```cpp
#include "Items/LimenNote.h"
```

### 2. Core Usage

`MyDiaryNote.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Items/LimenNote.h"
#include "MyDiaryNote.generated.h"

UCLASS()
class AMyDiaryNote : public ALimenNote
{
	GENERATED_BODY()

public:
	explicit AMyDiaryNote(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
};
```

`MyDiaryNote.cpp`:

```cpp
#include "MyDiaryNote.h"

#define LOCTEXT_NAMESPACE "MyDiaryNote"

AMyDiaryNote::AMyDiaryNote(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	NoteText = LOCTEXT("DiaryText", "The cellar key is under the third step.");
}

#undef LOCTEXT_NAMESPACE
```

`MyNoteReader.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Templates/SubclassOf.h"

class ALimenNote;

namespace MyNoteReader
{
	/** Text of a note that exists in the world. */
	FText ReadPlacedNote(const ALimenNote* Note);

	/** Default text of a note class, with no actor needed. */
	FText ReadNoteClass(TSubclassOf<ALimenNote> NoteClass);
}
```

`MyNoteReader.cpp`:

```cpp
#include "MyNoteReader.h"

#include "Items/LimenNote.h"

FText MyNoteReader::ReadPlacedNote(const ALimenNote* Note)
{
	return IsValid(Note) ? Note->GetNoteText() : FText::GetEmpty();
}

FText MyNoteReader::ReadNoteClass(TSubclassOf<ALimenNote> NoteClass)
{
	return ALimenNote::GetNoteText(NoteClass);
}
```

Call `ReadPlacedNote` from the code that handles the player's interaction, and pass the result to your own UI. The module does not display it.

<!-- TODO: add the interaction hook once ALimenItemBase behavior is documented -->

### 3. Set up the actor in the editor

1. Create a Blueprint child of `AMyDiaryNote`.
2. Add a visible mesh and configure the components that your `LimenInteraction` setup requires.
3. Place the Blueprint in a level.
4. To give one placed note different text, change **Note Text** in its Details panel.

In Blueprint, read a placed note through its **Note Text** variable. To read a note class, use **Get Note Text** from the `Limen|Interaction|Notes` category, which has a **Class** input.

## Verification

With the unchanged class defaults:

1. `MyNoteReader::ReadNoteClass(AMyDiaryNote::StaticClass())` returns `The cellar key is under the third step.`
2. `MyNoteReader::ReadPlacedNote` returns the same text for a placed note.
3. After you edit **Note Text** on that placed actor, `ReadPlacedNote` returns the new text and `ReadNoteClass` still returns the default.
4. `ReadNoteClass(nullptr)` returns empty text.

The module logs nothing. To check the module itself, run `Automation RunTests Limen.Interaction.Notes`.

## Common Pitfalls

* **Using the class lookup for a placed note.** `ALimenNote::GetNoteText(Note->GetClass())` ignores the instance's text. Call `Note->GetNoteText()`.
* **Picking the wrong Blueprint node.** The **Note Text** variable getter takes a note actor. The **Get Note Text** function takes a class.
* **Expecting a note screen.** No widget opens and no delegate fires from `LimenNotes`.
* **Expecting a saved read state.** Nothing is saved by this module. See [LimenArchives](limen-archives-overview.md) for collected and read entries.
* **Setting text at runtime.** There is no public setter. Add one in a C++ subclass, and replicate the change yourself in multiplayer.
* **Expecting an item image.** Notes do not create `ItemImageSceneCapture`.
* **Hardcoded strings.** Use `LOCTEXT` or a String Table so that note text can be localized.

## Next Steps
* [Architecture: Note Item](limen-notes-system-note-item.md)
* [Module Overview](limen-notes-overview.md)

<!-- TODO: link the ALimenNote API reference page once it is written -->
