# ULimenThreadPoolDeveloperSettings

| |
:--- | :--- |
**Module** | `LimenThreadPool` |
**Header** | `#include "Developer/LimenThreadPoolDeveloperSettings.h"` |
**Inherits** | `UDeveloperSettings` |
**Reflection** | `UCLASS(Config="Limen")` |

## Purpose & Role

`ULimenThreadPoolDeveloperSettings` stores the project's thread-pool configuration and supplies worker count, stack size, and priority when the subsystem creates its threads. The settings section is registered in **Project Settings > Game > Limen - Thread Pool**. The header labels this configuration Windows-only; in the implementation automatic thread-count detection returns a value only on Windows.

The subsystem first checks `bUseSubsystem` and `GetThreadCount()` to decide whether it can be created. Since `bUseSubsystem` defaults to false, configuring worker values alone does not enable the subsystem.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `bUseSubsystem` | `bool` | `false` | `EditAnywhere, Config` | Enables automatic subsystem creation. When false, `ShouldCreateSubsystem()` rejects the subsystem. |
| `bAutoDetermineThreadCount` | `bool` | `true` | `EditAnywhere, Config` | Selects platform-based worker sizing instead of `NumThreadsToUse`. |
| `NumThreadsToUse` | `int32` | `0` | `EditAnywhere, Config`, `EditCondition="!bAutoDetermineThreadCount"`, `ClampMin="0"` | Explicit worker count when automatic sizing is disabled. `GetThreadCount()` returns this value directly; the subsystem rejects a non-positive result. |
| `MemoryPerThreadInBytes` | `int32` | `512` | `EditAnywhere, Config`, `ClampMin="0"` | Stack-memory size passed to `FRunnableThread::Create` for each worker, in bytes. |
| `ThreadsPriority` | `EBP_ThreadPriority` | `Normal` | `EditAnywhere, Config`, `ClampMin="0"` | Priority cast to `EThreadPriority` and passed to each worker thread at creation. See [`EBP_ThreadPriority`](limen-thread-pool-api-ebp-thread-priority.md). |

## Functions

### `ULimenThreadPoolDeveloperSettings`

```cpp
ULimenThreadPoolDeveloperSettings();
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** A settings object initialized with the defaults listed above.
* **Behavior:** Sets normal priority, automatic count determination, zero explicit threads, a 512-byte per-thread stack setting, and disabled subsystem creation.

### `GetThreadCount`

```cpp
int32 GetThreadCount() const;
```
* **Specifiers:** C++ only; `const`.
* **Parameters:** None.
* **Returns:** `NumThreadsToUse` when automatic sizing is disabled. Otherwise, the Windows platform core count on Windows, or `0` on other platforms.
* **Behavior:** Does not apply a minimum or clamp the manual value. `ShouldCreateSubsystem()` refuses non-positive counts, and subsystem initialization separately clamps counts that exceed its available-core limit.

### `GetContainerName`

```cpp
virtual FName GetContainerName() const override;
```
* **Specifiers:** C++ only; `const`.
* **Parameters:** None.
* **Returns:** `"Project"`.
* **Behavior:** Places the settings in the project settings container.

### `GetCategoryName`

```cpp
virtual FName GetCategoryName() const override;
```
* **Specifiers:** C++ only; `const`.
* **Parameters:** None.
* **Returns:** `"Game"`.
* **Behavior:** Places the settings under the Game category.

### `GetSectionName`

```cpp
virtual FName GetSectionName() const override;
```
* **Specifiers:** C++ only; `const`.
* **Parameters:** None.
* **Returns:** `"Limen - Thread Pool"`.
* **Behavior:** Supplies the settings section identifier used by the editor settings panel.

### `GetSectionText` *(editor builds only)*

```cpp
virtual FText GetSectionText() const override;
```
* **Specifiers:** C++ only; `const`; declared under `WITH_EDITOR`.
* **Parameters:** None.
* **Returns:** An `FText` created from `GetSectionName()`.
* **Behavior:** Supplies the localized section title for the editor settings UI.

### `GetSectionDescription` *(editor builds only)*

```cpp
virtual FText GetSectionDescription() const override;
```
* **Specifiers:** C++ only; `const`; declared under `WITH_EDITOR`.
* **Parameters:** None.
* **Returns:** The text `"Windows Only!! Thread pool settings"`.
* **Behavior:** Supplies the section description displayed by the editor.

## Lifecycle & Usage Notes

These are config-backed project settings, read through `GetDefault<ULimenThreadPoolDeveloperSettings>()` by the subsystem during eligibility checks and thread creation. Changing the configured values after workers have been created does not itself recreate the pool; the implementation reads values during subsystem setup. Automatic count determination is zero off Windows, so automatic mode cannot pass the subsystem's positive-thread-count check there.

## Related
* [Thread-Pool Subsystem API](limen-thread-pool-api-ulimen-thread-pool-subsystem.md)
* [Worker Priority API](limen-thread-pool-api-ebp-thread-priority.md)
* [Module Overview](limen-thread-pool-overview.md)