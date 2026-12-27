# Documentation Guidelines — LimenFramework (JetBrains Writerside)

## Scope & Boundaries
- **Read-only source scope:** Strictly the assigned `<PluginName>/Source/<ModuleName>/` directory (plus `<PluginName>/<PluginName>.uplugin` when updating the plugin hub) and `Writerside/`. Do NOT run repo-wide globs, greps, or cross-module usage searches outside the assigned module.
- **Write scope (documentation only):** `Writerside/`
- **Do NOT modify or delete** any files outside `Writerside/` (including `.h`, `.cpp`, `.cs`, `.uplugin`, build/config files, and existing `.md` files).
- **Ignore build & IDE artifacts:** `Binaries/`, `Intermediate/`, `Saved/`, `DerivedDataCache/`, `.vs/`, `.idea/`, `.git/`, and any `*.generated.h` files.

## Writerside Layout & Naming
- **Writerside root:** `Writerside/`
- Before creating or editing topics, read `Writerside/writerside.cfg` to confirm the exact `.tree` filename and `topics/` directory path.
- **File naming (lowercase kebab-case, prefixed to prevent collisions):**
  - Plugin hub: `<plugin-name>-overview.md`
  - Module hub: `<module-name>-overview.md`
  - System description (1 per system): `<module-name>-system-<system-name>.md`
  - Quick Start (1 per system): `<module-name>-quickstart-<system-name>.md`
  - API reference (1 per public class, struct, interface, or enum): `<module-name>-api-<type-name>.md`
- **Markup:** Standard Markdown (`.md`) plus valid Writerside semantic elements (`<tabs>`, `<tip>`, `<warning>`, `<note>`, `<code-block>`). Do not invent custom XML tags.
- **Config safety:** Do not modify `writerside.cfg` unless explicitly requested.

## Granular Documentation Rules (No Shallow Summaries)
1. **Verify against source code:** Always read the actual `.uplugin`, `.Build.cs`, `Public/` headers, and `Private/` `.cpp` files before writing. Never guess signatures, defaults, or behavior.
2. **1 File per System (`<module-name>-system-<system-name>.md`):**
   - Explain the problem the system solves, its architecture, ownership/lifecycle (e.g., `UGameInstanceSubsystem`, `UWorldSubsystem`, `UActorComponent`), data flow, and decoupling boundaries.
   - Trace `Private/` implementations—do not just restate header comments.
   - Cross-link to the system's Quick Start and its related API pages.
3. **1 File per Quick Start (`<module-name>-quickstart-<system-name>.md`):**
   - Step-by-step setup: enabling the plugin, `.Build.cs` dependencies, required config/Gameplay Tags, and a complete, compilable C++ usage example verified against the headers.
   - Include common pitfalls or lifecycle gotchas if evident in the code.
4. **1 File per Class / Struct (`<module-name>-api-<type-name>.md`):**
   - **Never summarize a class in a few lines.** Every public class, struct, or interface gets its own dedicated page with full purpose, properties, methods traced from `.cpp`, delegates, and lifecycle notes.

## Incremental Plugin-Hub & Nested `.tree` Structure
When assigned a `<ModuleName>` inside `<PluginName>`:
1. **Plugin Hub (`Writerside/topics/<plugin-name>-overview.md`):**
   - Create if missing. Add or update **only** the entry for `<ModuleName>` (type/loading phase from `.uplugin`, key dependencies from `.Build.cs`, link to `<module-name>-overview.md`).
   - Do NOT add entries, placeholders, or descriptions for any other modules in `<PluginName>`.
2. **Module Hub (`Writerside/topics/<module-name>-overview.md`):**
   - Create or update with the module's overview and links to all its System, Quick Start, and API topics.
3. **Mandatory `.tree` Sync:**
   - Nest under `<plugin-name>-overview.md` -> `<module-name>-overview.md`, using container `<toc-element toc-title="...">` groups:
     - `Systems` (containing each `<module-name>-system-*.md`)
     - `Quick Start` (containing each `<module-name>-quickstart-*.md`)
     - `API Reference` (containing each `<module-name>-api-*.md`)
   - Preserve all existing entries for other plugins and modules untouched.

## Read-Only Extraction from Existing `.md` Files
- Check for existing `.md` files inside `<PluginName>/Source/<ModuleName>/` (and in `<PluginName>/` only if strictly scoped to `<ModuleName>`).
- Extract relevant design notes, usage instructions, and context, **verify all details against the current source code**, and fold them into the appropriate System or Quick Start topic.
- **Leave all original `.md` files untouched**—never move, edit, or delete them.
- Ignore `AGENTS.md`, `README.md`, `CHANGELOG.md`, `LICENSE.md`, and any `.md` files belonging to the plugin root or other modules.

## Writing Style
- Technical, thorough, and direct. Do not skip methods or compress explanations for brevity.
- Update existing topics in place rather than creating duplicate pages.
- If intent or behavior cannot be confirmed from the code, flag it with a `<!-- TODO: verify ... -->` comment instead of guessing.
- If you discover a definite code bug, broken compile-time check, or logic defect in the source, document the current behavior accurately and add a `<!-- BUG: <short description> -->` HTML comment on that page so it can be grepped later.

---

## Standard API Page Template (1 File per Class / Struct / Interface)
Every `<module-name>-api-<type-name>.md` file MUST follow this exact structure. Omit a section only if the type genuinely has none (e.g., omit **Delegates & Events** if the class declares none).

```markdown
# <TypeName>

| | |
| :--- | :--- |
| **Module** | `<ModuleName>` |
| **Header** | `#include "<Exact/Include/Path.h>"` |
| **Inherits** | `<BaseClass>` (and implemented `<Interfaces>`, if any) |
| **Reflection** | `UCLASS(...)` / `USTRUCT(...)` / `UINTERFACE(...)` / Plain C++ |

## Purpose & Role
Explain why this type exists, which system it belongs to, and when a developer should instantiate, query, or subclass it. Do not summarize in a single sentence—cover its actual responsibility and boundaries.

## Properties
Document every public and protected `UPROPERTY` or member variable.

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `PropertyName` | `FType` | `DefaultValue` | `EditDefaultsOnly, BlueprintReadOnly` | What this property controls and how the system reads or mutates it. |

## Functions
Document every public and protected method. Trace actual behavior from the `.cpp` file.

### `FunctionName`
```cpp
ReturnType FunctionName(ParamType ParamName) const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category = "...")` *(or `C++ only`)*
* **Parameters:**
  * `ParamName` — What it expects, valid ranges, or null-handling behavior.
* **Returns:** What is returned and under what conditions (e.g., `nullptr` if uninitialized).
* **Behavior:** Concrete explanation of what the implementation does, side effects, state changes, or delegates it broadcasts.

## Delegates & Events
| Name | Signature | When It Fires |
| :--- | :--- | :--- |
| `OnSomethingChanged` | `FOnSomethingChanged(NewValue)` | Exact condition in `.cpp` that triggers the broadcast. |

## Lifecycle & Usage Notes
Document ownership, initialization order (e.g., `Initialize()` vs. `BeginPlay()`), GC/threading constraints, or common pitfalls evident in the implementation. Include a short, verified C++ snippet if usage isn't obvious from the signatures alone.

## Related
* [Parent System](<module-name>-system-<system-name>.md)
* [Quick Start](<module-name>-quickstart-<system-name>.md)
```

---

## Standard System Page Template (1 File per System)
Every `<module-name>-system-<system-name>.md` file MUST follow this exact structure.

```markdown
# <SystemName>

| | |
| :--- | :--- |
| **Module** | `<ModuleName>` |
| **Entry Point** | `<PrimarySubsystem / Component Manager>` |
| **Dependencies** | `<Required .Build.cs from internal/external modules>` |

## Overview & Problem Solved
Explain what this system does, why it exists as a dedicated system, and when to use it versus an alternative.

## Architecture & Key Components
Break down the moving parts that make up this system (subsystems, components, interfaces, data assets, Gameplay Tags) and how they are decoupled.

| Type | Role |
| :--- | :--- |
| [`<ClassName>`](<module-name>-api-<type-name>.md) | Concrete responsibility in this system. |

## Lifecycle & Data Flow
Trace the runtime flow from `Private/` implementations:
1. **Initialization:** Where and when the system boots (e.g., `UGameInstanceSubsystem::Initialize`, `UWorldSubsystem::OnWorldBeginPlay`, component registration).
2. **Runtime Execution:** How requests enter the system, how state is updated, and which delegates or interfaces fire.
3. **Teardown:** Cleanup, handle invalidation, or GC considerations.

## Decoupling & Extension Points
Document the interfaces, virtual methods, `BlueprintNativeEvent` hooks, or Gameplay Tags designed for extending or swapping behavior without modifying the module.

## Limitations & Edge Cases
List any threading constraints, replication boundaries, tick/order-of-execution assumptions, or known caveats visible in the code.

## Related
* [Quick Start: <SystemName>](<module-name>-quickstart-<system-name>.md)
* [Module Overview](<module-name>-overview.md)
```

---

## Standard Quick Start Page Template (1 File per System)
Every `<module-name>-quickstart-<system-name>.md` file MUST follow this exact structure. Do NOT prefix the H1 title with `Quick Start:`—the `Quick Start` ToC group already provides that context.

```markdown
# <SystemName>

## Prerequisites
- **Plugin:** `<PluginName>` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"<ModuleName>"` to `PublicDependencyModuleNames` (or `PrivateDependencyModuleNames`) in your target's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "<ModuleName>" });
  ```
- **Required Setup:** Any required Gameplay Tags, Project Settings, Data Assets, or INI entries verified from the source. *(Omit if none.)*

## Minimal C++ Integration
Provide a complete, compilable example verified against the actual `Public/` headers.

### 1. Include the Required Headers
```cpp
#include "<Exact/Include/Path.h>"
```

### 2. Core Usage
```cpp
// Concrete, verified C++ example showing how to acquire the subsystem/component
// and perform the primary workflow of this system.
```

## Verification
State how the developer can confirm the integration works at runtime (e.g., expected return value, delegate firing, log category output, or visual/state change).

## Common Pitfalls
Call out real gotchas traced from the implementation (e.g., calling before `BeginPlay`, missing interface implementation, null subsystem in editor worlds, or unregistered tags).

## Next Steps
* [Architecture: <SystemName>](<module-name>-system-<system-name>.md)
* [`<PrimaryClass>` API Reference](<module-name>-api-<type-name>.md)
```