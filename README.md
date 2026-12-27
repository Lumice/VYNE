# VYNE

VYNE is an all in one mod menu that lets you manage your whole game A fully unlocked wardrobe, become any character, grant urself any weapon vehicle customization anywhere, a full barber/tattoo/body/wardrobe avatar editor, hidden interiors and map add-ons, and a clean, themeable interface with a quick-command menu.

**[Every feature is listed in the docs on GTAHub](docs/README.md)**, one page for each category, with all the quick commands. The [default keybinds](#keybinds) are further down.

Some features with descriptions:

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

## Tested on

- Larp
- Vodka
- LMB (LarpMoreBetter 0.9.0)

For GTA VI, Xbox Series build 1.0.2.1, story mode.

## Install guide

1. Download `VYNE-Release.zip` from [Releases](https://git.gtahub.st/Anh/VYNE/releases) and unzip everything.
2. Close the game and double-click `INSTALL-VYNE.cmd`.
3. It lists the emulators it finds. Type the number of yours, paste or drag its folder, or type B to browse.
4. Start the game the way you always do and press **F4** for the menu. **F5** is the quick bar.

You can also download only `INSTALL-VYNE.cmd` from Releases and double-click it: it gets the rest by itself.

**LMB:** pick the folder that has `larp-launcher.exe` in it. In the LMB launcher, leave **Clean Session** off, because it starts the game without mods.

**Updating:** close the game and run `INSTALL-VYNE.cmd` again. Your settings stay.

**By hand:** install [VISE](https://github.com/letilav0/VISE) (it is in the `vise` folder of the zip; if you have it already, leave it), then copy what is in the zip's `plugins` folder into VISE's `plugins` folder. On LMB you don't need VISE: copy what is in `plugins` (`VYNE.asi` and the `VYNE` folder) into LMB's `mods` folder. Nothing goes in the GTA 6 folder.

**Remove it:** run `UNINSTALL-VYNE.cmd`.

### Linux

VYNE also runs on Linux with [PengVIn](https://git.gtahub.st/pengvin-community/pengvin-community-mods) 0.3.2 or newer.

1. Download `VYNE-Release.zip` from [Releases](https://git.gtahub.st/Anh/VYNE/releases), the same file as for Windows, and unzip everything.
2. Close the game, open a terminal in the `VYNE-Release` folder and run `bash LINUX-ONLY.sh`.
3. It lists the PengVIn mods folders it finds. Press Enter for the first, type a number, or paste another.
4. Start the game, load story mode and press **F4**.

Everything it installs is in the zip, so you don't need Rust or a compiler. Only on systems older than about Ubuntu 24.04 it has to build VYNE, and asks before it installs what is missing. Run the script of a newer release to update, or `bash LINUX-ONLY.sh --uninstall` to remove VYNE. Your settings and other mods stay.

You can also download only `LINUX-ONLY.sh`: it gets the rest by itself.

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

## Updates

**1.0.3**

*New*
- **Parts from uniques** (Weapons > Gun Editor): put single parts of a unique gun on your own gun of the same kind, for example only its magazine.
- `INSTALL-VYNE.cmd` works on its own: download only that file and it gets the rest.

*Changed*
- **Save everything automatically** is on from the start. You can turn it off in Settings.

*Fixed*
- Gun shop: the unique or parts you pick stay on when you go back to the list and when you leave the shop.
- Gun shop: every part in a bundle is now unlocked, so all bundles should be for sale. If one still isn't, please send `shvi.log` from the VYNE folder.
- Save & Load shows what it last saved or loaded.
- Swapping guns on the weapon wheel answers faster, and the normal wheel comes up if the swap page does not.

*Linux*
- VYNE now runs on Linux with PengVIn. See [Linux](https://git.gtahub.st/Anh/VYNE#linux) in the install guide.
- `VYNE-Release.zip` is now for Windows and Linux. On Linux, run `LINUX-ONLY.sh` in it. Nothing has to be built on most systems.
- The wardrobe, gun shop and mechanic should now open when another mod, such as Wasted Extender or Villain Wear, changes the same parts of the game. Before, the mechanic said "NOT READY".

**1.0.2**

*LMB*
- VYNE now runs on LMB (LarpMoreBetter 0.9.0). The installer finds LMB, puts VYNE in its `mods` folder and leaves your other mods alone. VISE is not needed there. In the LMB launcher, leave Clean Session off.

*New*
- **Gun shop from anywhere**: the game's own gun shop screen, right where you are and free. You can modify any gun without buying it. It has a Your Guns tab and a Uniques tab, and you choose if guns go to your loadout or your stash.
- **Items + Money** (Player): over 1,600 items in 16 kinds with search, such as collectibles, memberships, food, contraband and hunted animals. You can hold items in your hands in 17 ways. Food goes in your hand and is only eaten when you click.
- Jewelry, drugs and cash come in one stash bag on your back, which keeps its things. There is a button to take it off.
- Carry up to 9999 of the things that stack, throwables too. Rows show how many you have.
- **Weapon Spawner by kind**: pistols, SMGs, shotguns and so on, with one search for all of them. Uniques and Standouts have a gold star and the word behind the name.
- **More ammo types**: flamethrower, fireballs, rockets, fireworks, flashbangs and smoke, and a slider for the size.
- Full Auto and Fast shooting work with throwables.
- The gravity gun brings things closer or further away with the mouse wheel or the D-pad.
- The mechanic menu has a Custom tab with Max Out Vehicle, and Open Mechanic Menu is the first row of Vehicle.
- Remove tracker, Auto Remove Tracker and Spawn without a tracker.
- Clear beach water when the sea is on land. Swamps and lakes keep their own water.
- Controller: RB + D-pad Up opens the menu (it was RB + D-pad Left) and you can change it. Hotkeys can be buttons held together.
- Save everything automatically, a switch for coordinates, and messages only when something goes wrong.
- A tip under the descriptions, and Take pictures of the menu in Settings.
- New commands: `gunshop` and `pictures`.

*Changed*
- Player, Vehicle and the home page are in a new order with fewer tabs. The same features are still there.
- The docs have every new feature.

*Fixed*
- The black screen some people had while the game was starting. If you still get it, please send `start.log` and `shvi.log` from the VYNE folder.
- Black water on flooded land.
- The Map row in the pause menu staying grey, and M not opening the map.
- Moving through the menu with the D-pad opened the phone.
- Tyres that could not be put on in the mechanic menu.
- The car driving off while you try engines in the mechanic menu, and the camera leaving the wheels.
- The camera sitting inside big wheels, such as on monster trucks.
- The empty slot on the weapon wheel now puts your long gun away.
- Criminal profile and relationship rows now change right away.
- Telekinesis on people with a helmet: the helmet comes off first.
- A freeze when a big animal grabbed someone.

**1.0.1**
- Fixed telekinesis: with your hands empty, clicking while you hold someone pulled out your gun instead of blowing their head up. It happened when Weapons anywhere was on.
- Fixed fly mode glitching and turning you around in water. Turning is smoother in vehicles too.
- The Online section is not part of this version.

Licence: GPL-3.0. Credits and the licences of the parts used are in [LICENSES](LICENSES).
