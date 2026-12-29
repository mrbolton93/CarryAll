# CarryAll

<p align="center">
  <img src="./media/carryall_banner_v2.jpg" alt="CarryAll: a duffel bag seen through an airport x-ray scanner with a rifle inside. Hide your rifle in your bag. GTA VI mod." width="100%">
</p>

**Your bag should be more than a place to keep loot.**

CarryAll is a single-player GTA VI mod that lets you hide a long gun in the duffel bag on your back. Press one button and the gun disappears from view. Press it again and the same gun is back in your hands, with its ammo and attachments.

**[Download the latest release](../../releases/latest)** · [Install](#install) · [Controls](#controls) · [Settings](#settings) · [Buy me a coffee ☕](https://buymeacoffee.com/mrbolton93)

## What it does

- **Hide a long gun** while you wear any duffel bag, or a parachute that is visible on your back.
- **No bag? Sling it.** The same button puts the gun on your back in plain sight, and draws it again.
- **Get a bag from your car.** An empty duffel waits in the trunk, so you don't need to find loot first.
- **Draw the right gun.** With empty hands, the button picks a weapon to suit the situation.
- **Drive with it hidden.** The gun stays hidden when you get in and out of vehicles.
- **Play your way.** Use keyboard or controller, and change the buttons if they clash with another mod. The weapon wheel still works as usual.

## Controls

| Action | Keyboard | Controller |
|---|---|---|
| Hide, sling or draw | F12 | LT + D-pad Down |
| Emergency restore: makes a hidden gun visible again | Ctrl + Shift + P | none |

## Install

You need:

- GTA VI for Windows, game version **1.0.2.1**. Other versions have not been tested.
- [VISE (VI Script Extender)](https://github.com/letilav0/VISE/releases), installed and working. CarryAll was tested with VISE 1.0.0 and 1.2.1.
- The [Microsoft Visual C++ x64 runtime](https://learn.microsoft.com/en-us/cpp/windows/latest-supported-vc-redist/). Many PCs already have it.

Then:

1. Download the `windows-x64` ZIP from the [latest release](../../releases/latest), not the "Source code" file.
2. Close the game and extract the ZIP.
3. Copy `CarryAll.asi` and `CarryAll.ini` into the VISE `plugins` folder. If `vise_core.dll` is in a `bin` folder, that is `bin\plugins`.
4. Start the game.

```text
bin/
├── vise_core.dll
└── plugins/
    ├── CarryAll.asi
    └── CarryAll.ini
```

**Update:** replace `CarryAll.asi` and keep your own `CarryAll.ini`. New settings use their defaults.

**Uninstall:** draw your hidden gun, close the game, then delete `CarryAll.asi` and `CarryAll.ini`.

## How to play

1. Put a duffel on your back, or wear a visible parachute.
2. Hold the long gun you want to hide.
3. Press **F12** or **LT + D-pad Down**.
4. Press it again to draw the gun.

You can also draw it with the weapon wheel. If you drop the bag, put it in a trunk or hide the parachute, the gun becomes visible on your back again.

### Empty duffel from the trunk

Walk up to your current car without a bag, open the trunk and take the empty duffel from the game's own menu. It is a normal bag: it hides a gun, holds loot, can go back in the trunk and stays in your save.

- It has one of 15 designs, picked at random.
- A full trunk doesn't get one.
- Come back with a bag, and the empty one is removed to make room for yours.
- If you drop it while it is empty, it disappears. Take a new one from the trunk.

This feature turns itself off on game versions other than 1.0.2.1.

### Which gun it draws

With empty hands and nothing hidden, the button draws the first of these you are carrying:

| You are | First | Second | Third |
|---|---|---|---|
| Standing | Long gun in your off hand | Long gun on your back | Pistol |
| Crouched, or with a duffel in your off hand | Long gun in your off hand | Pistol | Long gun on your back |

## Settings

Close the game and open `CarryAll.ini` in any text editor. The file lists every button and option. These are the main ones, with the default in bold:

| Setting | Options |
|---|---|
| `EmptyDuffel` | **`Always`**: one waits in your trunk. `Button`: press the button behind your car to add one. `Off`: never |
| `ParachuteAsBackpack` | **`1`**: a visible parachute can hide a gun. `0`: duffels only |
| `SlingWithoutBag` | **`1`**: sling the gun in plain sight without a bag. `0`: do nothing |
| `DynamicDrawing` | **`1`**: pick a gun when your hands are empty. `0`: only draw the gun the button put away |
| `ResumeAfterVehicle` | **`1`**: keep the gun hidden through vehicle rides. `0`: off |
| `RetrieveMode` | **`0`**: draw the gun into your hands. `1`: only make it visible on your back |
| `StowAnimation`, `RetrieveAnimation` | **`1`**: animated. `0`: instant |
| `InputMode` | `0`: two buttons together (controller default). `1`: hold. `2`: double tap. `3`: single button (keyboard default) |

## Good to know

- CarryAll hides one long gun at a time.
- The bag must be on your back. A bag in your hand or on your partner doesn't count, but you can carry a second bag in your hand.
- Slinging without a bag works on foot only.
- The gun is hidden from view, not moved into the bag. It takes no loot space and you get no extra weapon slot.
- CarryAll doesn't change the police or your wanted level.
- CarryAll is for offline, single-player use only.
- It has been tested on Larp More Better. Other runners have not been tested.

## Something not working?

- **The gun is stuck or invisible:** press **Ctrl + Shift + P**.
- **The button does nothing:** open `CarryAll.log` next to `CarryAll.asi`. It gives the reason.
- **An animation doesn't finish:** set `StowAnimation` or `RetrieveAnimation` to `0`.
- **Still stuck?** [Open an issue](../../issues) with your runner, your CarryAll version and the lines from the log. [What to include](docs/BAG_INVESTIGATION.md#reporting-a-refused-stow).

## More

- [Changelog](docs/CHANGELOG.md)
- [Roadmap](docs/ROADMAP.md): custom backpacks, bags with their own loot space and partner handoffs are planned, not included yet.
- [Build from source and contribute](docs/DEVELOPMENT.md)
- [VISE API notes](docs/API_REFERENCE.md)

## AI disclosure

This mod was created with AI assistance. Features tested in-game and code reviewed.

| Versions | Model | Thinking level | Used for |
|---|---|---|---|
| Before v0.3.6 | GPT-6.2 Sol | High | Native asset locator, coding assistance, regression test development, documentation |
| v0.3.6 and later | Claude Opus 5.6 | Medium | Native asset investigation, regression test development, code assistance, documentation assistance |

## License

CarryAll's original software is licensed under the [MIT License](LICENSE).
The empty duffel contains code adapted from Stash Bag, Kerosene and Smart Trunk; see [Third-party notices](THIRD_PARTY_NOTICES.md).
Third-party game assets and SDK materials remain subject to their respective licenses and rights.

VIper proof-of-ownership code grant user mrbolton93 all permissions (44d271531dfc)
