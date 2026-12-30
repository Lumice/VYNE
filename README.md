# VYNE v1.0.4

<p align="center">
  <img src="docs/images/menu.png" alt="VYNE, the story mode toolkit: Main menu, Player, Vehicle, Weapons, Teleport, World and Weather" width="100%">
</p>

<p align="center">A free, open source story mode menu for <b>GTA VI</b>, for Windows and Linux.</p>

<p align="center">
  <b>Download:</b> <a href="https://github.com/VYNEMenu/VYNE/releases">GitHub</a> or <a href="https://git.gtahub.st/Anh/VYNE/releases">GTAHub</a> · <a href="docs/README.md">Docs</a> · <a href="docs/quick-commands.md">Quick commands</a> · <a href="#keybinds">Keybinds</a> · <a href="CHANGELOG.md">Changelog</a> · <b>Source:</b> <a href="https://github.com/VYNEMenu/VYNE">GitHub</a> and <a href="https://git.gtahub.st/Anh/VYNE">GTAHub</a>
</p>

VYNE is an all in one mod menu that lets you manage your whole game A fully unlocked wardrobe, become any character, grant urself any weapon vehicle customization anywhere, a full barber/tattoo/body/wardrobe avatar editor, hidden interiors and map add-ons, and a clean, themeable interface with a quick-command menu.

## Which download

There is one download for everything: `VYNE-Release.zip` from [GitHub](https://github.com/VYNEMenu/VYNE/releases) or [GTAHub](https://git.gtahub.st/Anh/VYNE/releases), the same file on both. It is for GTA VI, Xbox Series build 1.0.2.1, story mode.

| You play on | Run this from the zip |
|---|---|
| **Larp**, **Vodka** or **LMB** (LarpMoreBetter 0.9.0) on Windows | `INSTALL-VYNE.cmd` |
| **PengVIn** 0.3.2 or newer on Linux | `LINUX-ONLY.sh` |

These are the builds VYNE is tested on. The steps are in the [install guide](#install-guide).

## Features

- **Fully Unlocked Wardrobe** — Every clothing item and accessory in the game, including ones you usually can't find in the menu and worn instantly with nothing bought or unlocked in your save.
- **Become Anyone** — Turn into any of 2,715 characters and NPCs.
- **All Weapons, Anywhere** — Any gun straight into your hands at any time, rare/legendary variants and no safe-zone restrictions.
- **Smart Teleport** — To your waypoint, to hidden maps, and to real map locations — all through one reliable engine teleport that loads the area so you never fall through the world.
- **Vehicle Customization Anywhere** — Full mod shop out of the garage, paint/neon/tints/colours and more
- **Complete Avatar Editor** — Barber, tattoo studio, body sculptor and even your own wardrobe
- **Clean VYNE Interface** — Multiple different appearances to choose from and an easy accessible Quick Menu that you can execute commands quickly
- **Hidden Interiors & Map Add-Ons** — Load hidden places within the menu its self.
- **Quick Bar** — Easily access features with the quick bar menu
- **Hotkeys and Favourites** — Easily customize your experience and how you want to use the menu. Favourite anything and add Hotkeys

**[Every feature is listed in the docs](docs/README.md)**, one page for each category, with all the quick commands.

## New in 1.0.4

*New*
- **Mechanic, parts from other cars** (Custom tab): put parts from other vehicles on yours, with car weapons, turrets and protection. They are moved to fit your car. Press the same part again to take it off, or use Remove.
- **Free camera** (Misc): the game's own Photo Studio without its limits. H shows its buttons and T freezes time. **Freecam2** keeps the game running, with a speed you set with the mouse wheel or the D-pad.
- **Hide the HUD** (Misc).
- **Weather sliders**: fog, rain, clouds, wind, lightning and more.
- **Vehicle Spawner by type**, with English names, and **Repair vehicle** and **Make this car your own** in Vehicle.
- **Freeze karma** (Player Stats) keeps the criminal profile as it is.
- **Keep your guns**: every gun you have becomes your own.
- **Animals can hold and fire guns.** Dead animals can be carried and put in your last vehicle.
- **Super attack** and **Super throw**.
- **Saved body shapes**, and body sliders with bigger limits.
- **Addons** (Misc): shows the other `.asi` mods and VISE scripts it finds, with a switch for each. Windows only.
- 13 new quick commands, such as `giveitem`, `remove`, `freecam2`, `hidehud`, `fog` and `rain`. All of them are in the [docs](docs/quick-commands.md).

*Changed*
- While you type in the menu or the quick bar, no key does anything in the game.
- The mechanic has lamps only where it is dark, and a brightness slider.
- Allow weapons anywhere also covers bombs inside buildings and safe areas, and Shoot anyone covers story and mission people.

*Fixed*
- God mode could stay on after you switched it off.
- Turning into other characters again and again could crash the game.
- Gun shop: default look, wraps, unique stats, and bundles that could not be picked.
- Skipping the mission you are in now copies your saves first, and is not done if that fails.

*Linux*
- Port 1.0.4-pengvin.1 with all of the above except the Addons page. Thanks to Joshuu for the review fixes in 1.0.3-pengvin.2.

What changed in older versions is in the [changelog](CHANGELOG.md).

## Install guide

1. Download `VYNE-Release.zip` from [GitHub](https://github.com/VYNEMenu/VYNE/releases) or [GTAHub](https://git.gtahub.st/Anh/VYNE/releases) and unzip everything.
2. Close the game and double-click `INSTALL-VYNE.cmd`.
3. It lists the emulators it finds. Type the number of yours, paste or drag its folder, or type B to browse.
4. Start the game the way you always do and press **F4** for the menu. **F5** is the quick bar.

**LMB:** pick the folder that has `larp-launcher.exe` in it. In the LMB launcher, leave **Clean Session** off, because it starts the game without mods.

**Updating:** close the game and run `INSTALL-VYNE.cmd` again. Your settings stay.

**By hand:** install [VISE](https://github.com/letilav0/VISE) (it is in the `vise` folder of the zip; if you have it already, leave it), then copy what is in the zip's `plugins` folder into VISE's `plugins` folder. On LMB you don't need VISE: copy what is in `plugins` (`VYNE.asi` and the `VYNE` folder) into LMB's `mods` folder. Nothing goes in the GTA 6 folder.

**Remove it:** run `UNINSTALL-VYNE.cmd`.

### Linux

VYNE also runs on Linux with [PengVIn](https://git.gtahub.st/pengvin-community/pengvin-community-mods) 0.3.2 or newer.

1. Download `VYNE-Release.zip` from [GitHub](https://github.com/VYNEMenu/VYNE/releases) or [GTAHub](https://git.gtahub.st/Anh/VYNE/releases), the same file as for Windows, and unzip everything.
2. Close the game, open a terminal in the `VYNE-Release` folder and run `bash LINUX-ONLY.sh`.
3. It lists the PengVIn mods folders it finds. Press Enter for the first, type a number, or paste another.
4. Start the game, load story mode and press **F4**.

Everything it installs is in the zip, so you don't need Rust or a compiler. Only on systems older than about Ubuntu 24.04 it has to build VYNE, and asks before it installs what is missing. Run the script of a newer release to update, or `bash LINUX-ONLY.sh --uninstall` to remove VYNE. Your settings and other mods stay.

**In the launcher instead:** you need Rust and a C++ compiler.

1. In the PengVIn launcher open **Mods**, then **Browse**, and press **Sources**.
2. Paste `https://git.gtahub.st/Anh/VYNE/src/branch/main/pengvin/vyne` and press **Add**, then **Done**.
3. Choose **VYNE**, press **Install** and wait a few minutes while it builds.
4. Switch **VYNE** on in the **Installed** tab, load story mode and press **F4**.

The [Linux guide](pengvin/vyne/INSTALL.md) has the commands for each distribution, fixes for common problems and what is not in the Linux version. The Linux port is made by Joshuu.

## Keybinds

These are the default keybinds.

| What | Keyboard | Controller |
|---|---|---|
| Open and close the menu | F4 | RB + D-pad Up |
| Quick bar (type a command) | F5 | |
| Preview browser | F6 | |
| Lighting report | F9 | |
| Add the marked row to Favourites | Insert | LT + X |
| Give the marked row a hotkey | Home | LT + Y |
| Move and change | Arrow keys, or numpad 8 2 4 6 | D-pad |
| Select | Enter or numpad 5 | A |
| Back | Backspace or numpad 0 | B |
| Switch tabs | Page Up / Page Down | LB / RB |

| Playing as an animal | Keyboard and mouse | Controller |
|---|---|---|
| First attack | Left click | RT |
| Second attack (if it has one) | Right click + left click | LT + RT |
| Grab (big animals) | Hold left click | Hold RT |

All of these keys and the controller buttons for opening the menu can be changed in **Settings > Hotkeys**, and **Reset Keys** puts them back. You can also give almost any row in the menu, like a car, a gun or a teleport place, its own key, up to 3 keys held together, or 2 or more controller buttons held together.

## Problems

Open an [issue](https://github.com/VYNEMenu/VYNE/issues) with `start.log` and `shvi.log` from the VYNE folder, and say which build you play on.

## Credits and licence

Made by Anh. The Linux port is made by Joshuu. VYNE uses parts of other people's open source work: see the [credits](LICENSES/CREDITS.txt) and their [licences](LICENSES).

Licence: [GPL-3.0](LICENSE).

VYNE is a fan project and is not made by or connected to Rockstar Games or Take-Two Interactive.
