# EStorageType

| |
:--- | :--- |
**Module** | `LimenStorage` |
**Header** | `#include "LimenStorageSubsystem.h"` |
**Inherits** | None (scoped enum with underlying type `uint8`) |
**Reflection** | Plain C++ enum: `FLimenStorageSubsystem::EStorageType` |

## Purpose & Role

`EStorageType` chooses how the subsystem maps serialized item records back to live `ULimenStorageItem` objects. It is nested in `FLimenStorageSubsystem`, and the protected `StorageType` member selects the callback used when `Load()` processes the current save data. The base subsystem initializes this policy to `Static`; derived storage implementations can configure the protected member for their intended data model.

## Values

| Value | Meaning |
| :--- | :--- |
| `Static` | Expects the participating objects to exist before load. The loader gathers valid objects of the exact saved class whose `ShouldLoadData()` returns true. If exactly one candidate exists, the callback passes it the record without a deterministic-ID check; if multiple candidates exist, the loader selects by deterministic ID. |
| `Dynamic` | Expects records to describe objects to create. Before processing records, the loader removes existing valid items whose `ShouldSaveData()` returns true and retains non-saveable items. It resolves each record's class, rejects invalid, abstract, deprecated, or superseded classes, constructs an object, and adds it to storage only if record loading succeeds. |

## Lifecycle & Usage Notes

This enum does not create or clear items by itself; it selects the `LoadFunctor` when the subsystem loads. `GetStorageType()` reports the active value, and there is no public setter in the base class. A derived storage class can configure the protected `StorageType`. In `Dynamic` mode, loading removes the existing saveable item set before restoring the saved snapshot; items for which `ShouldSaveData()` is false remain in storage.

## Related
* [Item Storage](limen-storage-system-item-storage.md)
* [Quick Start](limen-storage-quickstart-item-storage.md)
* [`FLimenStorageSubsystem`](limen-storage-api-flimen-storage-subsystem.md)