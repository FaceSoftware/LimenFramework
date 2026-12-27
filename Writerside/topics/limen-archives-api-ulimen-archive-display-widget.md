# ULimenArchiveDisplayWidget

| |
| :--- | :--- |
| **Module** | `LimenArchives` |
| **Header** | `#include "UMG/LimenArchiveDisplayWidget.h"` |
| **Inherits** | `ULimenWidget` |
| **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenArchiveDisplayWidget` is the project-extensible base widget associated with an archive entry. The archive class can expose a subclass through `GetDisplayWidgetClass()`, and the widget's `Archive` property provides the entry data to the UI implementation.

The C++ class supplies no reader layout, selection logic, or display methods; its `.cpp` contains no additional behavior. Implement the visual presentation in a Blueprint subclass or project-specific widget, and have the calling UI create and display it.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `Archive` | `TObjectPtr<ULimenArchive>` | `nullptr` unless supplied at widget creation | `UPROPERTY(BlueprintReadOnly, meta=(ExposeOnSpawn))` | Protected reference to the archive supplied to this widget when created. Blueprint can read it; the `ExposeOnSpawn` metadata allows the creating flow to provide it as a spawn input. |

## Lifecycle & Usage Notes

- The class is only a base and contains no C++ functions beyond those inherited from `ULimenWidget`. No archive assignment or widget creation occurs in this class's implementation.
- A concrete archive's `DisplayWidgetClass` can identify a subclass, but the caller is responsible for constructing the widget, supplying the archive, and presenting the result.
- `Archive` is a reflected object pointer, so the widget can access the supplied archive while it is alive under Unreal's object lifetime management.

## Related

* [Archive Collection System](limen-archives-system-archive-collection.md)
* [Archive Collection Quick Start](limen-archives-quickstart-archive-collection.md)
* [Module Overview](limen-archives-overview.md)