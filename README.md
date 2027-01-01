# CarryAll

<p align="center">
  <img src="./media/carryall_banner_v2.jpg" alt="CarryAll: a duffel bag seen through an airport x-ray scanner with a rifle inside. Hide your rifle in your bag. GTA VI mod." width="100%">
</p>

**Your bag should be more than a place to keep loot.**

CarryAll is a single-player GTA VI mod that lets you hide a long gun in the duffel bag on your back. Press one button and the gun goes into the bag. Press it again and the same gun is back in your hands, with its ammo and attachments.

**[Download the latest release](../../releases/latest)** · [Install](#install) · [Controls](#controls) · [Settings](#settings) · [Buy me a coffee ☕](https://buymeacoffee.com/mrbolton93)

## What it does

- **Hide a long gun** while you wear any duffel bag, or a parachute that is visible on your back.
- **No bag? Sling it.** The same button puts the gun on your back in plain sight, and draws it again.
- **Get a bag from your car.** An empty duffel waits in the trunk, so you don't need to find loot first.
- **Pack three long guns.** A duffel holds three, a parachute one.
- **Really off your body.** Your hands, your walk and the weapon wheel are as if the gun isn't there, so you can pick up another one.
- **Stow from the weapon wheel.** Highlight a long gun and press STOW, right beside DROP.
- **Draw the right gun.** With empty hands, the button picks a weapon to suit the situation.
- **Drive with it hidden.** The gun stays hidden when you get in and out of vehicles.
- **See what's in the bag.** The weapon wheel shows a count, such as BAG (2/3).
- **English, Spanish and French.** CarryAll follows the language of your game, or the one you pick.
- **Play your way.** Use keyboard, Xbox or PlayStation controller, and change the buttons if they clash with another mod.

## Controls

| Action | Keyboard | Controller |
|---|---|---|
| Hide, sling or draw | Right mouse + 2 | LT + D-pad Down (PlayStation: L2 + D-pad Down) |
| STOW in the open weapon wheel | 2 | D-pad Down |
| Emergency restore: puts your guns back on your body | Ctrl + Shift + P | none |

Xbox controllers work, and so does any controller that Steam Input or a similar tool shows as one. DualSense (PS5) and DualShock 4 (PS4) controllers are also read directly over USB or Bluetooth. A player confirmed it with a DualSense over USB. Bluetooth and the DualShock 4 haven't been confirmed yet, so please [report](../../issues) whether they work for you.

## Install

You need:

- GTA VI for Windows, game version **1.0.2.1**. Other versions have not been tested.
- [VISE (VI Script Extender)](https://github.com/letilav0/VISE/releases), installed in your runner and working. Tequila comes without it, so install it there first: [VISE's steps](https://github.com/letilav0/VISE#install-30-seconds). CarryAll was tested with VISE 1.0.0 and 1.2.1.
- The [Microsoft Visual C++ x64 runtime](https://learn.microsoft.com/en-us/cpp/windows/latest-supported-vc-redist/). Many PCs already have it.

Then:

1. Download the `windows-x64` ZIP from the [latest release](../../releases/latest), not the "Source code" file.
2. Close the game and extract the ZIP.
3. Copy `CarryAll.asi` and `CarryAll.ini` into the `plugins` folder next to `vise_core.dll`:

   | Runner | Folder |
   |---|---|
   | Larp More Better | `bin\plugins` |
   | Tequila | `plugins`, next to `tequila-launcher.exe`. Not inside the `native` folder |
   | Another runner | `plugins`, next to `vise_core.dll` |

4. Start the game and load your save. `CarryAll.log` now appears next to `CarryAll.asi`.

**No `CarryAll.log`?** Then CarryAll didn't load. Check that VISE is installed in the runner you start, and that both files are in the folder above.

**Update:** replace `CarryAll.asi` and keep your own `CarryAll.ini`. New settings use their defaults, and your buttons stay as they are. If you still have F12, **Reset to default** in the settings gives you right mouse + 2.

**Uninstall:** take your guns out of the bag, save, close the game, then delete `CarryAll.asi` and `CarryAll.ini`.

## How to play

1. Put a duffel on your back, or wear a visible parachute.
2. Hold the long gun you want to hide.
3. Hold **right mouse** and press **2**, or hold **LT** and press **D-pad Down**.
4. Press it again to draw the gun.

A gun in your hands always goes into the bag, so draw with empty hands. If you drop the bag, put it in a trunk or hide the parachute, the gun returns to your back.

**Saving and loading:** CarryAll forgets what is in the bag when you load a save, change character or close the game. Your guns are not lost: take them from the trunk of your car, with their attachments and ammo.

### Empty duffel from the trunk

Walk up to your current car without a bag, open the trunk and take the empty duffel from the game's own menu. It is a normal bag: it hides a gun, holds loot, can go back in the trunk and stays in your save.

- It has one of 15 designs, picked at random. You can also [choose the design](#choose-the-duffels-design).
- A full trunk doesn't get one.
- Come back with a bag, and the empty one is removed to make room for yours.
- If you drop it while it is empty, it disappears. Take a new one from the trunk.
- Opening it from the weapon wheel without loot inside makes it vanish too, even with guns in it. Walk around for about ten seconds: up to two guns come back to you, and a new duffel waits in the trunk. Take a third gun from the trunk.

This feature turns itself off on game versions other than 1.0.2.1.

#### Choose the duffel's design

1. Open VISE Menu (`F4` or `Insert`), then **Extensions & Custom Menus** > **CarryAll**.
2. Set **Empty duffel design** to **Specific**. A new row, **Specific duffel**, appears below it.
3. Pick one of the 15 designs in that row.
4. Walk about 10 meters away from your car and come back without a bag. The empty duffel in the trunk now has your design.

For a surprise with fewer pink bags, set **Empty duffel design** to **Random (Less Pink)** instead.

- Don't see these rows? Set **Empty duffel in your trunk** to **Always** or **With the button**.
- If that row says **With the button**, your choice counts for the next duffel you add.
- A duffel you already wear, or one left in the trunk from an earlier session, keeps its design. To replace it, take it out, empty it and drop it. A new one then waits in the trunk.

### Which gun it draws

With empty hands and nothing hidden, the button draws the first of these you are carrying:

| You are | First | Second | Third |
|---|---|---|---|
| Standing | Long gun in your off hand | Long gun on your back | Pistol |
| Crouched, or with a duffel in your off hand | Long gun in your off hand | Pistol | Long gun on your back |

### More than one long gun

Hide the first gun, hold the next one and press the button again. A duffel holds three, a parachute one. With empty hands, the button takes them out again, last one first.

- You can never carry more than two long guns outside the bag. With two on you, nothing comes out until you put one away.
- If you drop a duffel with three guns, two return to you. Take the third from the trunk of your car.
- A gun you found but don't own yet is only hidden from view, so it still uses its place on your body.
- Want fewer? Lower **Long guns per bag** in the settings.

### Stow from the weapon wheel

1. Open the weapon wheel and highlight a long gun.
2. Press **D-pad Down**, or **2** on the keyboard. STOW turns gray. Press again to cancel.
3. Close the wheel on that gun. You draw it, and CarryAll puts it away.

Beside STOW you see how many guns are in the bag, such as BAG (2/3). The count also shows with empty hands. At BAG (3/3) the bag is full, so STOW is gone.

STOW uses your own CarryAll buttons, so it changes with them. It shows only while a long gun you can hide is highlighted.

Open the wheel with the keyboard and STOW shows your key. With a controller it shows Xbox or PlayStation buttons. If it picks the wrong ones, set **STOW button style** in the settings.

If 2 also switches weapons in your keyboard layout, pick another **Second key** in the settings.

## Settings

**In the game:** open VISE Menu (`F4` or `Insert`), then **Extensions & Custom Menus** > **CarryAll**. Pick your buttons and options from lists, with keyboard, mouse or controller. Changes work at once and are saved for you. While VISE Menu is open, the CarryAll button does nothing, so you can't draw a gun by accident.

**In a text editor:** close the game and open `CarryAll.ini`. You only need this without VISE Menu, for the diagnostic shortcuts, or for key combinations such as `Ctrl+Shift+O`.

These are the main settings by their name in the file, with the default in bold:

| Setting | Options |
|---|---|
| `Language` | **`Auto`**: the language of the game, or English if CarryAll doesn't have it. `English`, `Spanish` or `French`: always that one |
| `EmptyDuffel` | **`Always`**: one waits in your trunk. `Button`: press the button behind your car to add one. `Off`: never |
| `DuffelDesign` | **`Random`**: any of the 15 designs. `RandomLessPink`: mostly plain ones. `Specific`: always the one in `SpecificDuffel` |
| `LongGunsPerBag` | `1`, `2` or **`3`**: how many long guns a duffel can hold |
| `WheelStow` | **`1`**: STOW and the bag count in the weapon wheel. `0`: off |
| `ParachuteAsBackpack` | **`1`**: a visible parachute can hide a gun. `0`: duffels only |
| `SlingWithoutBag` | **`1`**: sling the gun in plain sight without a bag. `0`: do nothing |
| `DynamicDrawing` | **`1`**: pick a gun when your hands are empty. `0`: only draw the gun the button put away |
| `ResumeAfterVehicle` | **`1`**: keep the gun hidden through vehicle rides. `0`: off |
| `RetrieveMode` | **`0`**: draw the gun into your hands. `1`: only make it visible on your back |
| `StowAnimation`, `RetrieveAnimation` | **`1`**: animated. `0`: instant |
| `ButtonStyle` | **`Auto`**: STOW shows PlayStation buttons while a DualSense or DualShock 4 is connected, else Xbox ones. `Xbox` or `PlayStation`: always those |
| `InputMode` | **`0`**: two buttons together. `1`: hold. `2`: double tap. `3`: single button |

## Good to know

- The bag must be on your back. A bag in your hand or on your partner doesn't count, but you can carry a second bag in your hand.
- Slinging without a bag works on foot only.
- A gun in the bag takes no loot space.
- The trunk's weapon menu still lists a gun that is in your bag. It is the same gun, not a copy. Take it there, and it leaves the bag.
- CarryAll doesn't change the police or your wanted level.
- CarryAll is for offline, single-player use only.
- It has been tested on Larp More Better. The empty duffel, stowing and drawing were also tested on native Tequila 0.8.3-rc2 and 1.1.0. Other runners have not been tested, except by players.

## Something not working?

- **The gun is stuck or invisible:** press **Ctrl + Shift + P**.
- **The button does nothing:** open `CarryAll.log` next to `CarryAll.asi`. It gives the reason.
- **An animation doesn't finish:** turn off **Animate hiding** or **Animate drawing** in the menu.
- **No CarryAll page in VISE Menu:** update VISE. `CarryAll.ini` always works.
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
