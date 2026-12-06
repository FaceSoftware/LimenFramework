### LimenCore automation tests

Tests live throughout the modules' `Private/Tests` directories and the thread
pool's `Private/AutomationTests`. They use Unreal's automation framework
and are compiled only with `WITH_DEV_AUTOMATION_TESTS`. No extra plugin or test
dependency is required.

### Coverage and findings

- Math: negative and half-value rounding, decimal precision and scaling overflow,
  large integer detection, angle snapping, signed projected angles, direction
  inverses, and wrapped ranges (including a single-value range).
- Geometry: default/invalid cones, rotated axes, radius, slant height, cached
  volume, and pivot rotation with nonuniform scale.
- Engine integration: transient-world actor/pawn rotation, null and unpossessed
  controllers, class-filtered closest actors, component surface distances, and
  translated/rotated cone sweeps with deduplication and invalid-query handling.
- Strings and grids: split endpoints/empty input, row-major coordinate round
  trips, allocation, resizing, and copying.
- Decimal numbers: canonical parsing, scientific notation, exact integral
  construction, signed addition/subtraction, tiny products, division scaling,
  zero divisors, and pairwise ordering. Division retains the existing 20-place
  truncation policy; zero divisors return the existing `NaN` representation.
- Attributes: clamping, freezing, additive/percentage maximum changes, and
  unapplied modification amounts. Maximum modifiers now change capacity rather
  than current value; safe modification returns the documented overflow.
- Timer: inactive construction, start/stop/restart/reset, and client BeginPlay
  preserving received state without calling the authority-only reset.
- Polymorphic data: typed assignment, independent copies, self-assignment, moved
  and empty values, serialization round trips, and rejection of negative or
  truncated payload sizes. Loading now reads payload bytes, and type extraction
  checks the stored size as well as the type ID.

The tests exposed and accompany fixes for the behaviors above. The initial
headless run reproduced failures in five math suites (angles, cones, directions,
rounding, and transforms). Attribute and decimal-number bugs were identified by
source inspection and fixed before that run; they are covered by regression
tests, not claimed as executed pre-fix failures.

The continuation run reproduced the timer's invalid initial state and a
polymorphic-data load consuming only 8 of 12 bytes before fixing them. Typed
assignment also incorrectly invoked a pointer conversion through its old
self-assignment check; that defect was fixed by inspection before the run.

This is focused coverage of the core utility and attribute modules, not an
exhaustive audit of every module in the plugin. UI, networking, asynchronous
subsystems, and gameplay/content integration need separate coverage. Cone traces
remain a sampled sphere-sweep approximation, not an exact cone intersection.
General malformed decimal input and arithmetic/comparisons involving `NaN` are
not given new semantics by this change.
Polymorphic data still uses process-local type IDs and raw trivially-copyable
payloads; this is not a portable, versioned persistence format.

### Run

In the editor, open **Session Frontend → Automation**, select **Standard Tests**,
and run tests matching `Limen.`. This includes Smoke, Engine and Product tests
with that prefix. New Performance and Stress workloads use separate prefixes;
see `../Tests.md` for their runner commands and `../Validation.md` for results.

The following PowerShell commands were verified from the project root using
Unreal Engine 5.8.4. Adjust the engine location for another installation.

```powershell
& 'C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat' 'HollowMileEditor' 'Win64' 'DebugGame' '-Project=C:\Repos\HollowMile\UnrealProject\HollowMile.uproject' '-WaitMutex' '-NoHotReloadFromIDE'
```

After the build succeeds:

```powershell
& 'C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Win64-DebugGame-Cmd.exe' 'C:\Repos\HollowMile\UnrealProject\HollowMile.uproject' '-unattended' '-nop4' '-nosplash' '-NullRHI' '-nosound' '-ExecCmds=Automation SetFilter Standard;RunTests ^Limen.' '-TestExit=Automation Test Queue Empty' '-ReportExportPath=C:\Repos\HollowMile\UnrealProject\Saved\Automation\LimenFinal' '-abslog=C:\Repos\HollowMile\UnrealProject\Saved\Logs\LimenFinal.log' '-stdout' '-FullStdOutLogOutput'
```

Use the matching DebugGame executable; the Development executable does not load
DebugGame plugin binaries. Do not append an immediate `Quit` command to the
automation command. Inspect the exported `index.json` as well as the process exit
code: Unreal can exit successfully even when individual tests fail.

See `../Tests.md` for the combined six-plugin verification result. Reports and
logs are generated under `Saved` and are not source artifacts.