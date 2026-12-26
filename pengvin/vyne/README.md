# VYNE for PengVIn

VYNE as a native mod for [PengVIn](https://git.gtahub.st/pengvin-community/pengvin-community-mods) on Linux. It is built from the same source as the Windows version, the rest of this repository, and needs neither VISE nor ScriptHook VI. Every feature and quick command is in [the docs](../../docs).

## Install

You need [PengVIn](https://git.gtahub.st/pengvin-community/pengvin-community-mods) 0.3.2 or newer, and two tools that build the mod on your computer.

**1. Install the tools** (skip what you already have)

Rust, on any distribution:

```sh
curl --proto '=https' --tlsv1.2 -sSf https://sh.rustup.rs | sh
```

The C++ compiler:

| Distribution | Command |
|---|---|
| Fedora, Nobara | `sudo dnf install gcc-c++` |
| Ubuntu, Debian, Mint | `sudo apt install g++` |
| Arch, CachyOS | `sudo pacman -S gcc` |

Close the PengVIn launcher and open it again afterwards.

**2. Add VYNE to the launcher**

1. Open **Mods**, then the **Browse** tab, and press **Sources**.
2. Paste this link and press **Add**:

   ```
   https://git.gtahub.st/Anh/VYNE/src/branch/main/pengvin/vyne
   ```

3. Press **Done**, choose **VYNE** in the list and press **Install**. Building takes a few minutes and about 3 GB of memory.

**3. Turn it on and play**

1. In the **Installed** tab, switch **VYNE** on.
2. Start the title, load story mode and press **F4** (controller: **RB + d-pad up**).

To update, open **Browse** again: VYNE shows when a newer version is there.

### If something goes wrong

| What you see | What to do |
|---|---|
| "needs Rust" or "needs a C++ compiler" | Do step 1, then restart the launcher. |
| F4 does nothing | Check that VYNE is on, and that you are in story mode. |
| F4 opens two menus | Another mod uses the same key: see [Shared keys](#shared-keys). |
| Anything else | Look in `.pengvin/logs/vyne.log` in your mods folder, and add it to your bug report. |

## Controls

| | Keyboard | Controller |
|---|---|---|
| Open or close the menu | F4 | RB + d-pad up |
| Move | Arrow keys | D-pad |
| Select | Enter | A |
| Go back | Backspace | B |
| Switch tabs | Page Up / Page Down | LB / RB |
| Quick bar (type a command) | F5 | |
| Preview browser | F6 | |
| Lighting report | F9 | |
| Favourite / hotkey for the marked row | Insert / Home | LT + X / LT + Y |

**Settings > Hotkeys** changes any of the keys and controller buttons. **Settings > Turn everything off** switches off all features at once.

The menu starts a second or two after you are in story mode. In an online or changing session VYNE stops, and stays off until the title is restarted, as on Windows.

## Shared keys

With two of these on, one press does both. Change the key in one of them.

- **F4:** Kerosene, ViceHook, Skyline and GyroAim
- **RB + d-pad up:** Kerosene
- **F5:** Protagonist Swap, Mission Replay, NSFWear and FruitBridge's microphone
- **F6:** Villain FPS, Mimi Police and Game Device
- **F9:** Topper Trainer, Leonida Undead, FasterMP and Webshooters
- **Insert:** VISE and Real Florida Overhaul
- **Home:** Variable Weather, x3gps, Aviator and FP Seat Height

## Not in this port

These need Windows or an online service. Their rows are still in the menu and do nothing, or say so:

- downloads
- the in-menu web browser and TV
- pasting from the clipboard, and graphics card temperatures
- "Take pictures of the menu" and the `pictures` command
- the menu's own fonts: text is in PengVIn's font, and letters it does not have (Cyrillic, Chinese) show as `?`

The banner and vehicle pictures are only in VYNE's Windows release, not in its source. To see them, copy that release's `vyne` folder (with `banners` and `vehicles`) into `.pengvin/data/vyne/` in the mods folder.

## Compatibility

Only for title version 1.0.2.1, on PengVIn 0.3.2 or newer (mod ABI 1.6). It needs no other mod: the part of ScriptHook VI that VYNE uses is built in. Settings, saved positions and hotkeys are kept in `.pengvin/data/vyne/`, and VYNE opens no file outside that folder.

## Building

It needs Rust and GCC's C++ compiler. In this folder:

    cargo build --profile quick

The result is `target/quick/libvyne.so`. `cargo test --release` tests it with a stand-in for PengVIn. With `VYNE_TITLE_EXE` set to your own copy of the title's executable, the test also checks every signature VYNE looks for in it, and opens the menu's pages.

- `build.rs`: copies VYNE's sources, swaps Visual C++'s `__try`, `fopen` and unmarked Win64 calls for the port's, and applies `port/port.patch`. VYNE's own files are never changed.
- `port/port.patch`: the other changes, mostly where VYNE hooks the title or gets memory from Windows
- the rest of `port/`: the ScriptHook VI host, the drawing and the "weapons anywhere" filters, over PengVIn's mod ABI
- `compat/`, `src/`: the Win32 stand-ins, the fault guard and the script fibers, from the community's Kerosene port
- `crates/pengvin-mod/`: PengVIn's mod ABI, from [pengvin-community-mods](https://git.gtahub.st/pengvin-community/pengvin-community-mods)

## Updating

With every VYNE release, the port needs its version raised (`python3 port/update.py version 1.0.2-pengvin.1`): the launcher only offers an update when it changes. `python3 port/update.py check` then tells whether `port.patch` still fits VYNE's source, and where it does not. [CLAUDE.md](CLAUDE.md) has all the steps, for people and for Claude.

## Credits and license

VYNE is made by Anh, and builds on the work named in `THIRD-PARTY.txt`. It is under the GNU GPL version 3 (`LICENSE`), and so is this port.
