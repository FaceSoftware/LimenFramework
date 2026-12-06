### Categories and workload additions

The combined DebugGame build, Fast regressions and local Performance/Stress suites passed; see `../Validation.md` for current reports. Historical pass counts below are separate. The user confirmed that no real service endpoint exists: **external backend/Steam contract implementation and validation are explicitly excluded**. No endpoint, credentials, authentication schema, or business contract was guessed. No secret is needed for the new local tests, and no new level/content asset is created.

#### Categories and selection

Every test has exactly one category. Reusable backend/HTTP/encryption/manager infrastructure tests remain `EngineFilter`; delivered chat gameplay tests are now `ProductFilter`, with existing names unchanged. New measurements use only `PerfFilter` and new stress cases only `StressFilter`.

| Test | Category | Coverage/metrics |
| --- | --- | --- |
| `LimenPerformance.Online.Encryption.PayloadScaling` | Perf | Deterministic seeded binary payloads of 16/1024/65536/1048576 bytes, trailing zeros, exact round-trip assertions, encryption/decryption time and MiB/s, ciphertext growth. Uses the real utility, not backend legacy encryption. |
| `LimenPerformance.Online.Chat.HistoryScaling` | Perf | 16/256/4096 messages, reverse chronological insertion, exact unique identities/counts and local notifications; real snapshot callback sorting; registration, history-copy, 32 snapshot-notification times, shallow history array capacity bytes (not total string heap). |
| `LimenPerformance.Online.Backend.ThroughputAndQueueLatency` | Perf | Extends the existing real `FHttpModule`/nonblocking loopback fixture: a 3x3 matrix of 64/1024/16384 payload characters and 1/2/4 outstanding requests, 12 requests per cell. Checks full JSON wire payload, response/status, exact completion count, retained capture release and capacity rejection. Logs requests/s, mean/p95 submit-to-complete-request-on-wire delay and p95 end-to-end delay. |
| `LimenStress.Online.Backend.TimeoutCancelTeardownCapacity` | Stress | 24 rounds: 8 successes, 8 configured timeouts, 8 cancellation/teardown cases with a response sent before teardown. 64 capacity rejection attempts each round; one/zero expected callbacks, delegate lifetime checks, capacity recovery, post-destroy rejection, late callback suppression across later HTTP ticks, GC/weak-lifetime checks every four bridges. |
| `LimenStress.Online.Manager.GenerationAndTeardown` | Stress | 128 local manager generations, 32 queued member events each; bounded unique member storage, old-generation suppression, repeated teardown, late event suppression, collection every eight retired managers. Uses the existing real manager callback-access fixture; this is not live Steam acceptance. |

Run `LimenPerformance.Online.` and `LimenStress.Online.` separately from Fast. There are no new Online multi-process variants or additional command-line options. The existing `Limen.Online.Backend.RealHttpLoopback` and `Limen.Online.` suites remain useful regression runs after the parent's combined build.

#### Prerequisites, interpretation, and exclusions

Local HTTP must be enabled and `127.0.0.1` socket binding allowed; loopback must bypass proxies. Only ephemeral IPv4 loopback ports are bound. The fixture serializes server-side service while allowing multiple native HTTP requests outstanding, so **submit-to-wire includes native HTTP/connection queueing, socket transmission and automation scheduling**. It is an observable combined queue delay, not instrumentation of a private queue or a production-service latency claim. The bridge itself rejects overflow rather than maintaining an unbounded queue. Timeout inputs are `0.2` seconds; per-case watchdogs are 15 seconds (stress) / 30 seconds (measurement), strictly hang protection rather than user latency budgets. Eight backend network-failure errors and eight specifically matched timeout warnings are expected by the new stress test; unexpected failures still fail visibly.

All new performance output uses `AddInfo`; the user authorized recording baselines without latency/throughput thresholds. Preserve machine/build/tick-rate metadata and reports when comparing runs. Cancellation is exercised through the bridge's real teardown path (there is no public standalone cancel API). Resource bounds are checked via admission rejection, released delegate captures, bounded membership and collectible retired UObjects; no claim of OS-wide memory/handle profiling is made. Local chat callback measurements do not establish multiplayer chat replication. Backend legacy encryption/TLS interoperability and real Steam service operations remain unvalidated and explicitly skipped under the clarified scope.

Files: additions are in existing `LimenBackendHttpTests.cpp`, `LimenOnlineUtilsTests.cpp`, `LimenChatHandlerTests.cpp`, `LimenOnlineManagerTests.cpp`, and this plugin's `Tests.md`. The loopback server backlog now permits queued local connections and does not accept a replacement before the previous completed response is retired. No runtime Online implementation or shared runner was changed.

### Binary-safe encryption follow-up (historical)

`FLimenOnlineUtils::Encrypt` now writes `LimenAES1:` followed by Base64 AES ciphertext with PKCS#7 padding. Nonempty inputs always receive padding, including a complete block when aligned. Trailing zero bytes, all-zero buffers, and embedded zeros are preserved exactly. Empty input retains the existing empty-output contract. The UTF-8/SHA1-derived AES key is unchanged.

`Decrypt` validates the complete PKCS#7 suffix for marked ciphertext and rejects invalid padding, empty marked payloads, and unsupported versions. Unmarked Base64 retains legacy zero-trimming behavior for compatibility; original trailing-zero counts in old ciphertext cannot be recovered. Existing ciphertext is not rewritten automatically. **Old readers cannot read new ciphertext**: update readers before deploying new writers, including any external consumers. The marker is outside Base64 so it cannot collide with valid old ciphertext.

This is a byte-preservation fix, **not an authenticated-encryption upgrade**: AES mode/key derivation are unchanged, there is no nonce or authentication tag, and padding validation does not establish integrity or reliably detect wrong keys. Do not use this as a secure transport protocol.

Validation: the new `Limen.Online.Utils.TrailingZeroBytes` test failed before the production fix. After rebuilding `HollowMileEditor Win64 DebugGame`, all **15 `Limen.Online.*` tests passed**, with zero automation warnings, failures, or not-run tests (`Saved\Automation\LimenEncryptionOnline\index.json`). The final implementation, including a legacy marker-name collision regression, passed **all 227 fast tests** in `Saved\Automation\Limen-26120500000000000000000000000045\Fast\index.json`, again with zero automation warnings, failures, or not-run tests. Added tests also exercise legacy zero-padded input, re-encryption, all valid padding lengths, malformed padding, and AES block boundaries. The pre-fix report is `Saved\Automation\LimenEncryptionRepro\index.json`. Packaged/rendered builds were not rerun for this follow-up.

Backend implementation and tests are unchanged by this follow-up. The existing real local HTTP-server tests are the generic framework's integration coverage; downstream services own authentication/business-rule/TLS acceptance for their deployments. No live Steam tests requiring accounts are run.

### Original HTTP test handoff (historical)

New work in this pass is restricted to `LimenOnline`. Existing utility/chat fixes and tests were preserved. No build, editor, or automation process was launched: the parent owns the combined build after all workers join. The new HTTP test was written and readiness reported before the backend fixes, but **has not been compiled or executed**, so there is no claimed red-to-green result.

### New real-transport coverage

`Limen.Online.Backend.RealHttpLoopback` uses the real `FHttpModule` client and an in-process nonblocking TCP server. It binds **only `127.0.0.1`**, requests an OS-assigned ephemeral port, and destroys its own sockets on exit. No external service, fixed port, Steam login, worker thread, or additional executable is needed. The `Sockets` module was added as a private dependency.

Sequential cases exercise:

- `POST`, `GET`, `PUT`, and `DELETE`, including endpoint/query preservation.
- Plain JSON with an empty encryption key, UTF-8 request and response bodies, header overwrite/removal, and clearing global headers.
- Verbatim `200` and `418` status/body propagation; an HTTP error response is not a transport failure.
- A peer closing without an HTTP response, the configured default timeout, and a per-request timeout overriding a ten-second default. The peer deliberately withholds timeout responses.
- One-request capacity rejection, recovery after success/error/timeout, one callback per accepted request, and retained-delegate release on completion.
- Explicit UObject teardown while a request is in flight: release the retained client callback immediately, suppress late completion, and reject requests after teardown.

Each case has a twelve-second watchdog. Timeout configuration is `0.3` seconds, with a tolerant completion upper bound of eight seconds; actual timing depends on HTTP/automation ticks. Exactly three backend network-failure log entries are expected (peer close and two timeouts); normal request-send errors are not suppressed. Restricted networking, disabled HTTP, proxies intercepting loopback, or unusually stalled ticks should fail visibly rather than skip the test.

### Backend fixes in this pass

- Track requests **before** `ProcessRequest`, preventing a synchronous completion from being added back into the pending set.
- Return the actual start-failure result and remove/unbind rejected requests instead of leaking capacity and reporting success.
- Release the native completion delegate before forwarding to the client; ignore completions no longer in the pending set.
- On `BeginDestroy`, detach callbacks and cancel outstanding requests; do not accept requests after destruction begins.
- Log normal sends at `Verbose`, not `Error`.

The loopback cases target ordinary completion and teardown behavior directly. Synchronous `ProcessRequest` rejection/completion is fixed by inspection but still needs a deterministic native-request injection seam or platform-specific reproducer; no fake HTTP pass is claimed.

### Parent validation after mandatory worker join

After the combined build, run `Automation RunTests Limen.Online.Backend.RealHttpLoopback`, then the `Limen.Online` automation prefix in the parent's normal headless editor runner. Retain the report/log and check callback counts, all three expected failures, timeout bounds, and teardown assertions. No runtime pass count is available from this worker. `git diff --check` was run on the Online scope; it is not a compilation or runtime test.

### Compatibility and remaining coverage

- The original HTTP pass did not change encryption. The binary-safe utility follow-up above supersedes its earlier trailing-zero limitation for newly written ciphertext; legacy reads remain ambiguous.
- Backend encryption is a distinct legacy ANSI-key/zero-padding/Base64 JSON-wrapper path, not the utility format. Its 32-byte local key buffer is passed `CharsToCopy + 1` as the copy size: keys of 32 or more characters are unsafe and must not be used until separately resolved. Unicode-key interoperability is also unverified. These cases are documented, not exercised through unsafe memory access or silently reformatted.
- TLS/certificates, encrypted backend interoperability, malformed URL/start rejection, and subsystem shutdown before GC remain separate integration needs. `GetRequestTimeout` and `GetGlobalHeader` remain incomplete APIs; changing their signatures is out of scope.
- Existing chat tests are local notification checks, not multiplayer replication proof. Existing utility tests do not establish external protocol compatibility.
- **No real Steam testing was performed:** no accounts are available. Lobby creation/join/invites, P2P travel, avatars, callback pumping, and Steam shutdown require suitable accounts and processes. `ShouldCreateSubsystem` currently returns `false`; this pass does not enable Steam or invent an offline success.