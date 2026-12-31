# Kirby: Redream

A native PC port of *Kirby's Return to Dream Land Deluxe* (Nintendo Switch). The game's own code is translated to C and compiled
for your PC, so no emulator runs underneath.

**Nothing of the game is in this repository or in the downloads.** You build it on your own PC from your own copy of the game,
dumped from your own Switch, with your own console keys. Not affiliated with or endorsed by Nintendo or HAL Laboratory.

## What you need

- Windows 10 or 11, 64-bit, with about 15 GB free on the drive you install to.
- A GPU with Vulkan 1.3. Developed and tested on an NVIDIA RTX 3060. AMD and Intel GPUs have not been tested yet.
- **The base game** (`.nsp`, `.nsz` or `.xci`, title id `01006B601380E000`, version 1.0.0). Updates are not supported yet.
- Your console's **`prod.keys`**, dumped with Lockpick_RCM. The installer finds it in `%USERPROFILE%\.switch` or in an emulator's
  key folder. Key values are never copied or shown.

## Install

1. Download **`Kirby-Redream-PC-Setup.exe`** from the [latest release](https://github.com/josiahg2502-glitch/Kirby-Redream/releases/latest)
   and run it. It unpacks the project, to `C:\Games\KirbyRedream` unless you choose another folder, and starts the installer.
2. The installer looks for your game files and keys by itself. Choose anything it missed, then press **Install**.
3. Start the game from the **Kirby Redream** shortcut on your desktop.

The first install compiles the game and every shader for your PC. That takes about half an hour on a fast PC, and it only happens
once. A new graphics driver compiles the shaders again when the game starts, in a few minutes.

## Star Gauntlet

This fork adds a boss rush made of bosses from several games. It is unfinished and in testing. It needs *Kirby's Return to Dream Land Deluxe* installed as above.

1. Install the game as described above.
2. Download this fork (green **Code** button, **Download ZIP**, unpack it) and, if you have them, put your own copies of *Kirby's Dream Land*,
   *Kirby's Dream Land 2* (USA, Europe; `.gb` or `.zip`) and *Kirby's Adventure* (NES, USA, Rev 1; `.nes` or `.zip`)
   into a folder named `games` in it.
3. Double-click **`Setup Star Gauntlet.bat`**. It compiles the mods on your PC and takes about two minutes the first time.
4. Double-click **`Play Star Gauntlet.bat`**. After you choose a file, the game begins inside Magolor's ship.

- **The ship's exit door** starts the run, with a rest room between two fights. At first that is Deluxe's own True Arena line-up with the bosses of the other games mixed in, in random order.
- **Talk to Magolor** to choose the run on his screen: presets (each game's normal list, hard list or both, or all games), single bosses in a tab for each game, and the order (chronological, original
  lists, sequence, random, grouped random). His Settings tab has the colors and a wider picture for the Dream Land fights, Deluxe's outlines, the Magolor helper, and what the names of bosses and characters show.
  A preset you have changed is called *Custom*. The menu works with the controller, the keyboard and the mouse (left click chooses, right click goes back, a click on the page number turns the page). Your choices are kept.
- **The mask clerk** in the ship is the character select. *Kirby ★ Dream Land (1992)* (the green mask), *Kirby ★ Adventure (1993)* (blue) and *Kirby ★ Dream Land 2 (1995)* (yellow) are the original Kirbys of those games. The one you pick plays at once, in the ship and in the fights of every game.
- **Rick, Kine and Coo**: when player one is *Kirby ★ Dream Land 2 (1995)*, one of the three waits in the rest room, picked at random. Touch him and he comes along into the next fights, with his own health. X sends him away again (L or R in Star Allies fights).
- Star Gauntlet has a save of its own (`build\userdata_doortest`), a copy of yours if you have one. Your real save is not touched, and the normal
  shortcut still plays the normal game.

| Bosses from | Needs | In the run after the setup |
| --- | --- | --- |
| Return to Dream Land Deluxe (all 21 fights of The True Arena) | nothing more | yes |
| Dream Land (Whispy Woods, Poppy Bros. Sr., Lololo, Lololo & Lalala, Kabula, Kracko Jr., Kracko, King Dedede) | your copy of the game | yes |
| Dream Land 2 (Whispy Woods, Nruff & Nelly, Sweet Stuff, Ice Dragon, Mr. Shine & Mr. Bright, Kracko, King Dedede, Dark Matter, Efreeti, Jumper Shoot, Master Green, Blocky, Mr. Frosty, Waiu, Captain Stitch) | your copy of the game | yes |
| Adventure (Poppy Bros. Sr., Mr. Frosty, Whispy Woods, Grand Wheelie, five fights with the Meta-Knights, Mr. Tick-Tock, Paint Roller, Bugzzy, Bonkers, Mr. Shine & Mr. Bright, Rolling Turtle, Kracko, Fire Lion, Heavy Mole, Meta Knight, King Dedede, Nightmare's Power Orb, Nightmare Wizard; each also as in the Extra Game) | your copy of the game | yes |
| Star Allies (Whispy Woods, King Dedede, Meta Knight, Pon & Con, Francisca, Flamberge, Zan Partizanne, Yggy Woods, Kracko, the EX forms of the three sisters, Hyness, Morpho Knight) | your own game file (`.nsp` or `.xci`), version 1.0.0 | yes |

The first setup with Star Allies unpacks your game file (about 3 GB more in the `build` folder) and takes about ten minutes longer. It needs your own `prod.keys`: the ones the installer of Kirby: Redream found, or a copy in `games`. An unpacked copy (a folder with `romfs` and `exefs`) works too, as `games/StarAllies`.

For testing: `Play Star Gauntlet.bat --list` lists all bosses, `--boss kracko` puts one of them behind the door, `--extra` adds the harder Extra Game versions of Dream Land's bosses, `--only poppy,kracko,landia-ex` makes a run of just these.

## Settings

Press **F1**, the **Home** button, or hold **- and +** together for a second to open PC Settings. It works with a controller. On the
game's menus, the map and the pause menu, **-** opens it too, and a small prompt shows where.

| Setting | What it does |
|---|---|
| Screen, Window size | Window, borderless or full screen |
| Resolution | 540p to 4K (810p is the console's 3D), whatever your window size |
| Widescreen | Fits the screen, up to 32:9. The 3D shows more at the sides, while the HUD and menus keep their shape |
| Frame rate, Vsync | 60 or 30 fps. Even pacing comes from locking to your monitor when it runs at a multiple of 60 Hz |
| Renderer | Vulkan (the default) or OpenGL |
| Save now | Saves your progress with the game's own save, whenever you want |
| Fast-forward | Speed while you hold Tab or press both sticks: 2x, 3x or 4x |
| Faster menus, loading | Runs the game 4x as fast while it opens files and 3x for a moment after a menu press |
| Controls | Rebind any button for any controller or the keyboard |
| Updates | Shows whether a new version is out, and installs it |
| Quit to desktop | Closes the game |

Some settings take effect at the next start, and those are marked with `*`. All of them are also in `config\graphics.ini`, each with
an explanation.

## Mods

Put mods in the `mods` folder of your install. File mods (`romfs`) work as they do on an emulator, and code mods are DLLs that can
hook any function of the game. See [docs/MODS.md](docs/MODS.md).

## Steam Deck

There is no native Linux or Steam Deck build for now, and running through Proton has not been tested. It may work, because the
renderer is Vulkan and the game uses the whole screen on small displays: build the game on a Windows PC, copy the install folder
over, and add `work\kirby_redream.exe` to Steam as a non-Steam game.

## Known issues

- **Save now is not a save state.** It uses the game's own save, so you come back where the game normally puts you, not at your exact
  spot in a stage. [docs/DEVELOPMENT.md](docs/DEVELOPMENT.md) says what stands in the way.
- **The game has not been played from start to finish.** Stage 1-1, three copy abilities and the Whispy Woods boss were played with
  scripted input, and an automated check opened 107 rooms across every level and boss and took pictures of each one.
- **Magolor's Epilogue has not been tested as a mode**, because it unlocks after the story. 12 of its 39 rooms crashed when opened
  with Kirby outside the mode, which may not happen in the mode itself.
- PC Settings is a page of its own in the game's style, not an entry in the game's pause menu.
- Faster menus only cover file loading and the moment after a menu press. Other animations run at normal speed.
- Cutscene movies stay 16:9 on an ultrawide screen, with bars at the sides.

## For developers

[docs/DEVELOPMENT.md](docs/DEVELOPMENT.md) is the development log: how the port works, what was found and how to reproduce it.

## License

GPL-3.0, see [LICENSE](LICENSE). Based on TomodachiLife-recomp and ssbu-recomp.
