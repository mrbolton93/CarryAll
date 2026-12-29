# CarryAll

If you enjoy what I do, consider supporting me: [Buy me a coffee](https://buymeacoffee.com/mrbolton93) ☕
<p align="center">
  <img src="./CarryAll.jpg" alt="CarryAll" width="100%">
</p>

**Your bag should be more than a place to keep loot.**

Turn your duffel into an extra way to carry your gear around Vice City. Sling your longarm away when you're done with it, explore the city without a rifle on display, and pull it back out when you need it. No inventory swapping, extra weapon spawning or complicated menus: just one button for both stowing and retrieving.

## Features

- Stow a longarm while carrying a duffel bag or wearing a visible parachute.
- With no bag, the same button slings the weapon visibly on your back and draws it again.
- Dynamic drawing: with empty hands, the button picks a weapon by stance and by what is in your off hand.
- Take an empty duffel from the trunk of your car, so you can hide a longarm without finding loot first.
- Retrieve the same weapon with its ammunition and attachments intact.
- Optional native sling and unsling animation requests, for a more natural transition.
- Keep your stow state when getting into and out of vehicles, and restore weapon visibility when you drop or store the bag.
- Play with a keyboard or Xbox-compatible XInput controller; customize bindings and input modes to suit your other mods.
- Continue to use the normal weapon wheel whenever you want.

## Requirements

- A working Windows x64, single-player GTA VI setup with [VISE (VI Script Extender)](https://github.com/letilav0/VISE/releases) installed and loading ASI plugins.
- A VISE runtime providing the 1.x native-call ABI (minor version 1 or higher). The session used for live testing ran VISE 1.0.0 on Larp More Better; compatibility with every other runner or release has not been established.
- The Microsoft Visual C++ x64 runtime, if it is not already installed: [Microsoft download and instructions](https://learn.microsoft.com/en-us/cpp/windows/latest-supported-vc-redist/).
- Optional: an XInput-compatible controller.

The supported native profile used for development is **1.0.2.1**, as documented in [VISE's installation guide](https://github.com/letilav0/VISE/blob/main/docs/getting-started.md). This identifies the target game executable/profile, not your launcher or runner's version number. Other profiles have not been tested. If VISE is already working in your setup, you do not need to reinstall it solely for CarryAll. A separate ViceHook installation, Developer SDK, Visual Studio, CMake, and extra Lua mods are not required to play with CarryAll.

## Installation

No compilation required when installing a prebuilt release.

1. Download the Windows x64 release ZIP from the repository's [Releases page](../../releases) (not GitHub's automatic **Source code** archive).
2. Close the game and extract the ZIP. It contains `CarryAll.asi`, `CarryAll.ini` and the licenses.
3. Copy `CarryAll.asi` and `CarryAll.ini` into the **VISE `plugins` folder** in your runner's directory. If your launcher places `vise_core.dll` in a `bin` folder, use `bin\plugins` instead. The INI must sit beside the ASI. For an update, replace the old ASI and retain your customized INI.
4. Launch the game normally. You're ready to go!

For example, your runner directory might look like this:

```text
bin/
├── vise_core.dll
├── vise.log
└── plugins/
    ├── CarryAll.asi
    └── CarryAll.ini
```

## How to play

1. Carry a duffel bag on your back, or wear a parachute and keep it visible.
2. Draw the longarm you want to stow.
3. Press **F12** on the keyboard, or **LT + D-pad Down** on your controller.
4. Press the same combination again to retrieve your weapon.

Without a duffel or parachute, the same button slings the weapon on your back in plain sight. Press it again to draw it. This works on foot only.

### Empty duffel from the trunk

Walk up to your current car without a bag, open the trunk and choose the empty duffel in the game's own menu. It is a normal bag: it hides a longarm, takes loot and can go back in the trunk. It takes one of the trunk's places, so a full trunk gets none. The bag stays in your save. This needs game version 1.0.2.1. Set `EmptyDuffel` to `Button` to get one only when you press the stow button behind the car, or to `Off`.

### Dynamic drawing

With empty hands, the button also draws a weapon you put away yourself, chosen to suit the situation: the off-hand long gun always comes first. Standing, the long gun on your back is next, then your pistol. Crouched, or with a duffel in your off hand, the pistol is next instead. Set `DynamicDrawing=0` to turn this off.

If you draw the weapon normally using the weapon wheel, CarryAll releases its stow state automatically. If you drop the bag, put it in your vehicle's trunk or hide the parachute, your slung weapon becomes visible again. With both on, CarryAll uses the duffel.

### Default controls

| Action | Keyboard | Controller |
|---|---|---|
| Stow / retrieve | F12 | LT + D-pad Down |
| Emergency restore | Ctrl + Shift + P | — |

## Configuration

Close the game and edit `CarryAll.ini` with any text editor. All input modes and supported buttons are documented inside the file. The INI is created with defaults if missing; if upgrading, missing options use their defaults.

```ini
[Gameplay]
RetrieveMode=0
StowAnimation=1
RetrieveAnimation=1
ParachuteAsBackpack=1
SlingWithoutBag=1
DynamicDrawing=1
ResumeAfterVehicle=1
EmptyDuffel=Always
```

| Setting | Options |
|---|---|
| `RetrieveMode` | `0` = draw the original weapon; `1` = restore it to your back without drawing |
| `StowAnimation` | `0` = instant; `1` = request animated sling |
| `RetrieveAnimation` | `0` = instant; `1` = request animated unsling (Draw mode only) |
| `ParachuteAsBackpack` | `0` = duffels only; `1` = a visible parachute also allows stowing |
| `SlingWithoutBag` | `0` = do nothing without a bag; `1` = sling the weapon visibly instead |
| `DynamicDrawing` | `0` = only draw what the button put away; `1` = with empty hands, draw a carried weapon chosen by stance and off hand |
| `ResumeAfterVehicle` | `0` = disabled; `1` = preserve stow intent through vehicle transitions |
| `EmptyDuffel` | `Always` = one waits in the trunk of your current car; `Button` = the stow button adds one behind the car; `Off` = never |
| `InputMode` (keyboard and controller separately) | `0` = two-button combination; `1` = hold; `2` = double tap; `3` = single button |

Restart after making changes. If a binding conflicts with the game or another mod, remap it in the INI. If an animation does not complete, set its option to `0` to use the instant selection instead; the original weapon remains accessible via the wheel.

## Compatibility and current limits

- CarryAll currently requires a verified duffel or visible parachute worn on the controlled character's back and supports one original longarm on the supported back attachment point. A partner's bag does not count toward your stow eligibility. You can carry a second bag in hand while the first is on your back, but a hand-carried bag alone does not allow stowing. A parachute that is owned but hidden does not count. Any bag type worn on the back is accepted; stow is refused if the bag records are incomplete or ambiguous.
- Stow is virtual: it changes the weapon's visibility while preserving your original inventory item. It does not create an additional weapon slot or transfer a firearm to the bag's loot inventory. It does not disable the game's wanted system.
- Stowing with one or two bags, retrieval, controller toggle, bag ownership checks and vehicle entry, driving and exit were tested on Larp More Better with v0.3.5 to v0.3.7. Stowing with a parachute, slinging without a bag and dynamic drawing were tested there with v0.4.0. The empty duffel (`EmptyDuffel=Always`) was tested there with v0.5.0, in trunks with six and ten places. Other runners have not been tested.
- Custom backpacks, additional loot capacity and partner weapon handoffs are planned rather than included in this release.
- For offline, single-player use only. No multiplayer support is claimed.

If something stops working, use **Ctrl + Shift + P** to cancel stow and restore visibility. Check `CarryAll.log` beside the ASI, or `vise.log`, for `[CarryAll]` messages; a refused stow logs its reason. To uninstall, restore visibility in-game, close the game, and remove `CarryAll.asi` and optionally `CarryAll.ini` from the VISE plugins folder.

---

## For developers

The source is included for anyone interested in compiling, debugging or contributing. Normal players can ignore this section.

### Development requirements

- Windows x64 and the working VISE setup above for live tests.
- Visual Studio 2026 with **Desktop development with C++**, MSVC x64 and Windows SDK; Visual Studio 2022 is an alternative with its matching generator.
- CMake **4.2+** for the default Visual Studio 2026 generator ([CMake documentation](https://cmake.org/cmake/help/latest/generator/Visual%20Studio%2018%202026.html)). Project minimum is 3.24 with a supported alternative generator.
- [VISE Developer SDK](https://github.com/letilav0/VISE/releases), extracted separately (development SDK: 1.0.1, header ABI 1.10; CarryAll uses just the ABI 1.1 prefix). No SDK sources or binaries are bundled here.

### Build from source

Place the extracted SDK under `sdk/VISE-Offline-Luau-0.1.0-windows-x64/`, or pass its root (the directory containing `include/vise.h`). Open PowerShell in the project directory:

```powershell
.\build.ps1
# Or use a separately extracted SDK:
.\build.ps1 -SdkDir "C:\path\to\VISE-SDK"
# Visual Studio 2022 alternative:
.\build.ps1 -Generator "Visual Studio 17 2022"
```

The default generator is Visual Studio 2026. Build outputs are written to `build/Release/` and `releases/v0.5.0/`. To stage a player ZIP after a successful build (using the unmodified default INI from source):

```powershell
Compress-Archive -LiteralPath @(
    '.\releases\v0.5.0\CarryAll.asi',
    '.\CarryAll.ini',
    '.\LICENSE',
    '.\THIRD_PARTY_NOTICES.md'
) -DestinationPath '.\releases\CarryAll-v0.5.0-windows-x64.zip' -Force
```

Do not publish the package until it has passed a real Windows SDK build and in-game testing. The repository is source-only; prebuilt release archives are separate.

### Tests and technical documentation

- [Changelog](docs/CHANGELOG.md)
- [Roadmap](docs/ROADMAP.md)
- [VISE API reference and verification notes](docs/API_REFERENCE.md)
- [Development guide](docs/DEVELOPMENT.md)
- [Bag diagnostics and reporting a refused stow](docs/BAG_INVESTIGATION.md)

Optional synthetic tests (Linux/WSL with a C++20 compiler):

```bash
bash tests/run-mock.sh
```

These tests validate the state machine, input gestures, configuration and mocked native calls, not actual game animations, Windows ABI compatibility or rendering. The mock headers are test doubles, never part of the release build.

Keep the SDK, launcher/game assets, generated builds/releases, saves, logs, raw inventory snapshots and personal configuration out of Git. Use the default `CarryAll.ini` as the published template.

## AI Disclosure

This mod was created with AI assistance. Features tested in-game and code reviewed.

**Model:** GPT-6.2 Sol
**Thinking Level:** High
**Use:** Native asset locator, coding assistance, regression test development, documentation

### Transition to Claude as of v0.3.6

**Model:** Opus 5.6
**Thinking Level:** Medium
**Uses:** Native asset investigation, regression test development, code assistance, documentation assistance

## License

CarryAll's original software is licensed under the [MIT License](LICENSE).
The empty duffel builds on work from Stash Bag, Kerosene and Smart Trunk; see [Third-party notices](THIRD_PARTY_NOTICES.md).
Third-party game assets and SDK materials remain subject to their respective licenses and rights.
