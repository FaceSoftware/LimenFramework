# Type Registry & Polymorphic Data

 | |
 :--- | :--- |
 **Module** | `LimenCore` |
 **Entry Point** | `FLimenPolymorphicData`, `FLimenTypeRegistry` |
 **Dependencies** | `LimenCore`, `Core` |

## Overview & Problem Solved

`FLimenPolymorphicData` holds one value of any trivially copyable C++ type behind a single non-template type, and remembers which type it was. `FLimenTypeRegistry` supplies the numeric type identity used for that check, without requiring reflection (`USTRUCT`) or RTTI.

Use it to pass small plain-data values through a common channel at runtime, inside one process. Do not use it for:

* values that own memory (`FString`, `TArray`) — they do not compile;
* data saved to disk or sent to another machine — type IDs are not stable between runs;
* reflected, replicated or Blueprint-visible data — it is not a `USTRUCT`. Prefer Unreal's `FInstancedStruct` there.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 `FLimenTypeRegistry` | Static, exported class in `LimenCore.h`. `GetTypeID` assigns an ID to a type on first use. |
 `FLimenPolymorphicData` | Exported struct in `Utils/LimenPolymorphicData.h`. Owns a heap byte buffer plus a type ID and size. |

### FLimenTypeRegistry

`template<typename T> static uint32 GetTypeID()` returns a function-local `static const uint32` initialized with `++TypeCounter`, where `TypeCounter` is a private `TAtomic<uint32>`. Consequences:

* IDs start at 1; zero is never assigned.
* First-time initialization is thread-safe. The test `Limen.Core.TypeRegistry.ConcurrentTypeInitialization` checks 128 types initialized through `ParallelFor` for distinct, stable, non-zero IDs.
* The value depends on the order in which types are first requested.
* `T`, `const T` and other distinct template arguments get distinct IDs.

### FLimenPolymorphicData

 Member | Behavior |
 :--- | :--- |
 Default constructor | Empty: type ID `uint32(-1)`, size 0, no buffer. |
 Copy constructor, copy assignment | Deep copy. Self-assignment is safe. |
 Move constructor | Transfers the buffer and empties the source. There is no move assignment operator, so `A = MoveTemp(B)` copies. |
 `operator=(const T&)` | Replaces the contents with a byte copy of the value. Requires a trivially copyable `T`. |
 `ContainsDataType` | True when a buffer exists and both size and type ID match `T`. |
 `As` | Checks with `checkf`, then `memcpy`s into a local `T` and returns it. `T` must be default-constructible. |
 `operator T()` | Implicit form of `As`. |
 `Serialize(FArchive&)` | Writes or reads type ID, size, then raw payload bytes. |

## Lifecycle & Data Flow

1. **Initialization:** A default-constructed container is empty and allocates nothing. No module setup is needed. A type receives its ID the first time it is assigned or queried.
2. **Runtime Execution:** Assignment stores the ID, `sizeof(T)` and a new buffer. Readers call `ContainsDataType` and then `As`.
   When loading, `Serialize` first drops the old buffer, then rejects a negative size, an archive already in error, or (when the archive reports position and total size) a size larger than the remaining bytes. On rejection it marks the archive with `SetError()` and leaves the container empty. An error while reading the payload also empties the container.
3. **Teardown:** The buffer is a `TUniquePtr` and is freed with the container. Stored pointers are not owned and nothing is destructed.

## Decoupling & Extension Points

Producers and consumers only need to agree on the payload type. There are no virtual methods, delegates or registration hooks, and the registry cannot map an ID back to a type or name.

## Limitations & Edge Cases

<warning>
Serialized type IDs are process-specific. Because IDs are handed out in first-use order, data written in one run (or on one machine) can be rejected in another, or can match a <b>different</b> type of the same size and be silently reinterpreted.
</warning>

<warning>
<code>As</code> guards only with <code>checkf</code>. In builds where checks are compiled out (Shipping by default), a wrong or empty extraction copies <code>sizeof(T)</code> bytes from a null or smaller buffer. Always call <code>ContainsDataType</code> first.
</warning>

* **Module boundaries:** the header comment promises one ID per type across DLLs. `GetTypeID` is a member template, which `LIMENCORE_API` does not export, so in modular (editor) builds each DLL is expected to instantiate its own static and get its own ID for the same `T`. A value stored in one module would then fail `ContainsDataType` in another. Monolithic builds are not affected. The existing tests run inside one module and do not cover this. <!-- TODO: verify cross-module ID identity in a modular build -->
* **Pointers:** raw pointers are trivially copyable and accepted. A stored `UObject*` is invisible to garbage collection, and serializing it writes a memory address.
* **`FName` and similar handles:** raw bytes of process-local indices are not portable.
* **`bool` conversion:** `bool Value = Container;` calls `As` for `bool`; it is not an "is empty" test.
* **Archive with unknown size:** if `TotalSize()` is negative (some streaming archives), the size bound is not applied and a corrupt size can trigger a large allocation.
* **No format versioning or endian handling of the payload.** Padding bytes of structs are written as they are in memory.
* **Not reflected:** no `UPROPERTY`, no replication, no `operator==`, and no `operator<<` for archives.
* **Threading:** type ID creation is thread-safe; a single container is not synchronized.

## Related

* [Quick Start: Type Registry & Polymorphic Data](limen-core-quickstart-type-data.md)
* [Module Overview](limen-core-module-overview.md)
