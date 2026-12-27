# Development

## Verified environment

- Project: C:\Games\Mods\CarryAll
- Launcher/runtime: America's Launcher, Larp More Better; VISE bundle manifest version 1.0.0, target game build 1.0.2.1, ABI 1.1.
- SDK: release v1.0.1 archive extracted as sdk\VISE-Offline-Luau-0.1.0-windows-x64; headers declare ABI 1.10.
- Visual Studio 2026 Community, MSVC 19.52 x64, CMake 4.3.1.
- Git and VS Code are installed.
- Native C++20 ASI; use a size-checked ABI 1.1 prefix against the newer SDK. Never call slots after resolve_native_name without confirming runtime support.
- original offline test host loaded v0.2.0 successfully (host ABI 1.10). In-game ABI 1.1 also worked.
- Set info->size = sizeof(*info) in plugin init; do not expect host to initialize this output field.

## Build and deploy

One command: .\build.ps1 from project root. It initializes VS tools if necessary, configures CMake, builds x64 Release, verifies exports, and packages versioned ASI. No auto-deploy. Retain previous releases. Do not restore capacity-control experiments unintentionally.

The updater provides a complete source replacement plus documentation and a comparison script. The previous files are backed up before overwrite, avoiding repeat-insertion failures. Reapplying the updater does not append duplicate definitions. If a build fails, report the first meaningful error and do not deploy.

## Snapshot design

Ctrl+Shift+K is edge-triggered; obtain current character inventory and weapon GUID; query original item; ascend record-parent links to highest readable ancestor; enumerate breadth-first. Deduplicate by the exact first 16 bytes of each item record's GUID. Capture both reported record parent and traversal parent to avoid confusing relationships. All native calls are read-only.

Limits: 8,192 unique records, 32,768 child probes, 8,192 children per record, depth 24, 24 parent ascents. Up to six child reads per gameplay callback (each resolves and invokes a native); startup/inspection has separate small native calls. Cancel or shutdown keeps a partial CSV. Completed traversal may be limited by failed reads/caps. CSV generation and disk I/O are also bounded by the per-tick child-probe budget; this does not guarantee zero performance impact.

A completed CSV has a matching summary.txt with root stop reason, counts and status. "complete" means the reachable tree was traversed within limits, not proof of the entire character inventory. If the root cannot be located, start with the same weapon next time. Do not alter the bag/player state while scanning. No atomic game snapshot is available; streaming/state updates could change data during collection.

The scanner uses record layouts shown in user-supplied wardrobe code. Hash/slot/GUID were verified for a weapon; child count and traversal worked in v0.2.4. Equipped byte was misleading for the weapon tested. Raw 128-byte records are exported without assigning meanings to additional offsets. The comparison script diffs structural fields and shows candidate subtrees, not quantity interpretations or raw-byte-only changes.

## Validation before release

- v0.2.5 source passed a Linux C++20 synthetic VISE/Win32 stub test with 647 unique inventory records, a deliberate duplicate, a candidate subtree, no more than six child reads per tick, cancellation, and shutdown.
- This is not actual SDK compilation, Windows runtime testing, or a gameplay test. Build on the user's PC against the real SDK and manually test before relying on the release. The PowerShell updater/comparison script were reviewed but not executed in Windows PowerShell in the build environment.


## v0.2.6 mock validation (not Windows/game validation)
Synthetic C++20 host compilation and tests passed for a carried bag, one target, refused hand-held and ambiguous targets, manual restore, automatic restore when bag disappears and refusal with no bag. Subsequent v0.2.6 live test confirmed point 9 and visibility effects for the tested weapon. Shutdown avoids native calls outside the gameplay callback; restore manually before unload.

## v0.3.0 mock validation (not Windows/game validation)

Compiled source against a synthetic C API and Windows stub with g++ C++20 and strict warnings. Tested root ascent and depth-limited search (five child probes before the direct bag checks, while 600 unrelated deeper items were skipped), selection-to-unarmed, one unique attachment-point match, manual restore, automatic restore on bag removal and weapon draw, no bag and two occupied-parent refusal. This is not verification of actual SDK types or the newly invoked native signatures/effects. Build and test in the user's real runner using a disposable save. The previously tested manual workflow is still available under K / holster / J.

## v0.3.1 mock validation

Compiled with g++ C++20, strict warnings, synthetic Windows and VISE C ABI headers. Verified default INI creation/loading, custom modifiers and F-keys, disabled optional keys, rejected disabled Restore and out-of-range settings, duplicate fallback, shallow stow, long vehicle transition without timeout, temporary bag absence on vehicle transition, same-instance exit resume, draw/drop/manual cancellation, configured resume disabled, timeout, bag replacement and restore retry without re-hiding. Hash-specific vehicle call has five slots, verified in mock. The real game, SDK headers, Windows build and PowerShell updater were not executed here. Vehicle detection uses community static analysis rather than a game-tested signature on the user's runner.

## v0.3.2 mock validation

Compiled with strict C++20 warnings against synthetic Windows, XInput and VISE headers. Tests covered startup held input, combination and single-press release edges, hold threshold, double-tap timeout, INI validation and legacy keybind migration, independent keyboard/controller toggle dispatch, disconnect/reconnect while held, trigger mask parsing, original GUID draw and back-only retrieval, failed draw confirmation, bag disappearance before vehicle detection (extended predicate false, vehicle handle true), long-drive suspension, resume with same bag, drop/timeout, bag GUID replacement, disabled resume, and restore retry. No actual Windows SDK or game input tests were possible. No scanner traversal logic was changed.

User approval is required before expanding the agreed scope or changing established architecture. Use the existing source and small targeted patches; deliver versioned source/build updates with no automatic game deployment.

## v0.3.3 mock validation

Strict C++20 with synthetic Windows/XInput/VISE API. Tested non-forced animated holster request waits for a stable original back attachment; instant mode still uses the old forced selection; LT+DPadDown, input gestures, GUID Draw and Back modes remain functional in the mock. Reproduced child change before vehicle detection without clearing a valid override, verified bag return, simulated game resetting visibility inside a vehicle, exit with no restore/re-hide pair, immediate drop/trunk restore, child-gap expiry, missing point recovery, replacement GUID cancellation, and restore retry. Source tests in the separate GitHub package run via tests/run-mock.sh. This verifies logical behavior, not actual native animations or Windows SDK compilation. No change to full inventory traversal or weapon retrieval native.

GitHub package contains source-only build files, default settings, docs and mock tests. Exclude the SDK, reference downloads, game files, generated builds/releases, backups, logs and raw inventory data. Repository staging is separate from the current installed project; do not automatically publish or choose a license.

## v0.3.3 entry/draw revision validation

The user confirmed v0.3.3 exit no longer exposes the weapon, but entry still does. Synthetic tests now simulate game resets before entry recognition and during a confirmed child gap, direct entry predicate alone, fallback when that probe is unavailable, bounded extension, empty parent during entry, missing/duplicate point, same-GUID recovery and immediate restore behavior. Animated draw is asynchronous in the mock: test visibility restoration before selection, original-GUID confirmation, timeout, instant and Back settings. All passed with strict C++20 warnings. Gameplay animation, visibility during actual entry and Windows/VISE build remain unverified. For the next live test capture `[CarryAll]` logs, including `entering=`, `Vehicle entry confirmed`, `Animated draw requested` and `Retrieval verified` or timeout.

## v0.3.3 ownership revision validation

Mock inventory now models one shared root with two distinct character branches and the observed slot/inventory mapping. Tests assert neither/partner-only bag rejection before holster, acceptance of one owned bag even if the other branch has one or more bags, both variants, explicit owner mismatch and missing owner reads during vehicles, handoff while stowed, unsupported inventory, ambiguity in own container, manual path refusal for the partner and complete snapshot preparation for the controlled character only. Strict C++20 regression suite passed. The Windows max-macro conflict is fixed by the parenthesized standard-library function spelling; actual SDK build still needs verification. Live test both protagonists, the two observed bag variants, drop/trunk/handoff, then entry/draw. The full diagnostic CSV remains structurally compatible; its candidate field now recognizes both known hashes in the known bag slot.

<!-- CarryAll v0.3.4 -->
## v0.3.4 diagnostics

See BAG_INVESTIGATION.md for player support and controlled test scenarios.
Build as before. Diagnostics follow the ASI/INI location at runtime rather
than an absolute build-machine path. Keep CarryAll.log*, CarryAll-snapshots,
and their comparisons out of Git. Strict C++20 synthetic tests passed; the
Windows compiler, PowerShell scripts and live runner still need verification.

<!-- CarryAll v0.3.5 -->
## v0.3.5 development handoff

Root CLAUDE.md/AGENTS.md and docs/HANDOFF.md define restrictions and historical
context. Windows build and user deployment remain manual. Mock suite now tests
both character inventories, both list orders, two carried bags, unknown back
type, malformed/duplicate/unknown slot, hand add/remove, confirmed slot swap,
hand-only refusal, trunk hints, no-back manual refusal, duplicate containers,
exact GUID preparation, and old input/visibility/vehicle/log logic. Strict
C++20 compilation and tests passed; not proof of live native behavior.
