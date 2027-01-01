# Development

## Verified environment

- Project: C:\Games\Mods\CarryAll
- Launcher/runtime: America's Launcher, Larp More Better; VISE bundle manifest version 1.0.0, target game build 1.0.2.1, ABI 1.1.
- SDK: release v1.0.1 archive extracted as sdk\VISE-Offline-Luau-0.1.0-windows-x64; headers declare ABI 1.10.
- Visual Studio 2026 Community, MSVC 19.52 x64, CMake 4.3.1.
- Git and VS Code are installed.
- Native C++20 ASI; use a size-checked ABI 1.1 prefix against the newer SDK. Never call slots after resolve_native_name without confirming runtime support.
- The original offline test host loaded v0.2.0 successfully (host ABI 1.10). In-game ABI 1.1 also worked.
- Set info->size = sizeof(*info) in plugin init; do not expect host to initialize this output field.

## Build from source

You need:

- Windows x64, and a working VISE setup for live tests. CarryAll needs a VISE
  runtime with the 1.x native-call ABI, minor version 1 or higher.
- Visual Studio 2026 with **Desktop development with C++**, MSVC x64 and the
  Windows SDK. Visual Studio 2022 also works with its own generator.
- CMake **4.2+** for the Visual Studio 2026 generator
  ([CMake documentation](https://cmake.org/cmake/help/latest/generator/Visual%20Studio%2018%202026.html)).
  The project minimum is 3.24 with another supported generator.
- The [VISE Developer SDK](https://github.com/letilav0/VISE/releases), extracted
  separately. This repository contains no SDK files.

Put the SDK in `sdk/VISE-Offline-Luau-0.1.0-windows-x64/`, or pass its root (the
folder that contains `include/vise.h`). Run one of these in the project folder:

```powershell
.\build.ps1
# With the SDK somewhere else:
.\build.ps1 -SdkDir "C:\path\to\VISE-SDK"
# With Visual Studio 2022:
.\build.ps1 -Generator "Visual Studio 17 2022"
```

The output goes to `build/Release/` and `releases/v0.6.1/`. To make the player ZIP
with the default INI:

```powershell
Compress-Archive -LiteralPath @(
    '.\releases\v0.6.1\CarryAll.asi',
    '.\CarryAll.ini',
    '.\LICENSE',
    '.\THIRD_PARTY_NOTICES.md'
) -DestinationPath '.\releases\CarryAll-v0.6.1-windows-x64.zip' -Force
```

Do not publish a package before it has passed a real Windows SDK build and in-game
testing. Keep the SDK, launcher and game files, builds, releases, saves, logs,
inventory snapshots and personal settings out of Git.

## Build and deploy

One command: .\build.ps1 from project root. It initializes VS tools if necessary, configures CMake, builds x64 Release, verifies exports, and packages versioned ASI. Add `-Install` to also
copy CarryAll.asi into the Larp More Better plugins folder (`-PluginsDir` for
another runner). It never copies the INI. Without `-Install` nothing is deployed. Retain previous releases. Do not restore capacity-control experiments unintentionally.

## Hot loading (developer option)

VISE can replace a plugin while the game runs. Set `enable_plugin_watch = true`
in `vise.ini` before launching, then copy a new CarryAll.asi over the old one.
VISE runs it from `plugins/.vise-hot/`; CarryAll still uses the INI, log and
snapshots in `plugins/`. Leave it off for normal play:

- VISE skips the early start that `vise-textures` relies on, so texture
  replacements may not apply.
- Plugins that look for data beside their own file can miss it. A custom radio
  plugin found 0 music files when run from `.vise-hot`.

A reload forgets an active stow. The new copy makes the back weapon visible
once when it starts. Reference:
https://github.com/letilav0/VISE/blob/main/docs/modding-guide.md

## Snapshot design

Ctrl+Shift+K is edge-triggered; obtain current character inventory and weapon GUID; query original item; ascend record-parent links to highest readable ancestor; enumerate breadth-first. Deduplicate by the exact first 16 bytes of each item record's GUID. Capture both reported record parent and traversal parent to avoid confusing relationships. All native calls are read-only.

Limits: 8,192 unique records, 32,768 child probes, 8,192 children per record, depth 24, 24 parent ascents. Up to six child reads per gameplay callback (each resolves and invokes a native); startup/inspection has separate small native calls. Cancel or shutdown keeps a partial CSV. Completed traversal may be limited by failed reads/caps. CSV generation and disk I/O are also bounded by the per-tick child-probe budget; this does not guarantee zero performance impact.

A completed CSV has a matching summary.txt with root stop reason, counts and status. "complete" means the reachable tree was traversed within limits, not proof of the entire character inventory. If the root cannot be located, start with the same weapon next time. Do not alter the bag/player state while scanning. No atomic game snapshot is available; streaming/state updates could change data during collection.

The scanner uses record layouts shown in user-supplied wardrobe code. Hash/slot/GUID were verified for a weapon; child count and traversal worked in v0.2.4. Equipped byte was misleading for the weapon tested. Raw 128-byte records are exported without assigning meanings to additional offsets. The comparison script diffs structural fields and shows candidate subtrees, not quantity interpretations or raw-byte-only changes.

## Tests

`bash tests/run-mock.sh` compiles the plugin against synthetic Windows, XInput
and VISE headers with strict C++20 warnings and runs the regression suite. It
covers input gestures, INI parsing, stow and retrieve, both characters, one and
two bags, any back bag type, vehicle transitions, refusals, log rotation and
snapshots. Passing does not prove Windows SDK compatibility or live behavior.

`settings_menu.cpp` can also run against VISE Menu's own row code, to notice a change in its
function table. With a copy of the VISE source in `$VISE`:

```bash
mkdir -p /tmp/menu
g++ -std=c++20 -I "$VISE/sdk/include" -I "$VISE/plugins/vise-menu/src" \
    -c tests/mock/real_vise_menu.cpp -o /tmp/menu/menu.o
g++ -std=c++20 -DREAL_VISE_MENU -I tests/mock -I src \
    tests/mock/settings_menu.cpp /tmp/menu/menu.o -o /tmp/menu/run
(cd /tmp/menu && ./run)
```

Live test for the settings menu, with a backup of your `CarryAll.ini`:

1. Open VISE Menu > Extensions & Custom Menus > CarryAll. All rows are there and show your settings.
2. Move through **Key** and **Button** with keyboard and controller. No gun is stowed or drawn.
3. Pick a new key, wait a second and close the menu. The new key works and the old one doesn't.
4. Set **Second button** to the same as **Button**. The top row explains it, and closing the menu undoes it.
5. Restart the game. The settings are still there, and the comments in `CarryAll.ini` too.

### Adding a setting

1. Add it to `Settings` and `apply_value()` in `CarryAll.cpp`, and to both default INIs.
2. Add one line to `rows()` in `settings_menu.h`. A test fails if you forget.

Before a release:

1. Run the mock tests.
2. Build with the real SDK using `build.ps1`.
3. Live-test both characters: no bag, one bag, two bags, partner-only, dropping
   each bag, a bag from a new source, and vehicle entry, driving and exit.
   Confirm the same ammo and attachments after retrieval.
4. Check `CarryAll.log` for the expected version and refusal reasons.

Results for each version are in CHANGELOG.md. Snapshot and log instructions are
in BAG_INVESTIGATION.md.
