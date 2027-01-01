<h1 align="center">Star Gauntlet Deluxe</h1>

<p align="center">
  A boss rush for Windows with the bosses and Kirbys of several games, built from your own copies.
</p>

<p align="center">
  <a href="LICENSE"><img alt="License: GPL-3.0" src="https://img.shields.io/badge/license-GPL--3.0-blue"></a>
  <img alt="Platforms" src="https://img.shields.io/badge/platforms-Windows-ff8fba">
  <img alt="Status: in testing" src="https://img.shields.io/badge/status-in%20testing-yellow">
</p>

<p align="center">154 fights from seven games, run from Magolor's ship, with up to 4 Player Co-Op.</p>

> [!IMPORTANT]
> Star Gauntlet Deluxe does not include any game. You need a legal dump of **Kirby's Return to Dream
> Land Deluxe** from a copy you own, and your own console keys. The other games are optional. Star
> Gauntlet Deluxe is an unofficial fan project and is not affiliated with or endorsed by Nintendo or
> HAL Laboratory. Kirby is a trademark of Nintendo and HAL Laboratory.

## Download

There is no release yet: download the
[current version](https://github.com/JR3DFUL/Star-Gauntlet-Deluxe/archive/refs/heads/main.zip) and extract the whole ZIP.
It is built on [Kirby: Redream](https://github.com/josiahg2502-glitch/Kirby-Redream), the native PC port of Return to
Dream Land Deluxe, and sets that up as well. If you have Kirby: Redream already, it uses yours.

The [documentation](docs/README.md) has pages for players ([install](docs/player/install.md),
[controls](docs/player/controls.md), [bosses](docs/player/bosses.md), [characters](docs/player/characters.md),
[settings](docs/player/settings.md), [saves](docs/player/saves.md)) and for [modders](docs/MODS.md).

## Getting started

Open `Star Gauntlet Deluxe.bat`. In its window, choose your copy of Return to Dream Land Deluxe, your keys and any of the
optional games, then select **Install**. The first time takes about 40 minutes on a fast PC, and about 20 more with
Kirby Star Allies. After that, the same window has the **Play** button, and adds more games later.

Choose a file, and the game begins inside Magolor's ship.

| Game | Needed | Adds |
| --- | --- | --- |
| Return to Dream Land Deluxe | Yes | 34 fights |
| Dream Land | Optional | 16 fights, Kirby (1992) |
| Adventure | Optional | 44 fights, Kirby (1993) |
| Dream Land 2 | Optional | 15 fights, Kirby (1995) |
| Dream Land 3 | Optional | 12 fights, Kirby (1997), Gooey |
| Kirby 64 | Optional | 18 fights |
| Star Allies | Optional | 15 fights |

[Install](docs/player/install.md#supported-games) has the supported versions, with their sizes and checksums.

## Controls

On a keyboard, walk with the arrow keys or WASD. A is Enter, B is Backspace, X is X, Y is Y, and + is =. On a controller,
the buttons are those of the Switch game. F1, or Home on a controller, opens PC Settings.

[Controls](docs/player/controls.md) lists all buttons and how to change them.

## Features

- **Boss rush:** leave the ship by its exit door to start the run. There is a rest room with healing and abilities
  between two fights.
- **Bosses as they are:** the bosses of the older games are run by their own game's program, and those of Star Allies
  by its own scripts, in their own arenas.
- **Magolor's screen:** talk to Magolor to choose the run. It has presets for each game (normal, hard, both) and
  for all games, every boss in a tab of its game, and the order: chronological, original lists, sequence, random or
  grouped random. It shows only the games you have set up.
- **Characters:** the mask clerk in the ship changes who you play. Kirby (1992), Kirby (1993), Kirby (1995) and Kirby (1997)
  move and fight as in their own games, in the fights of every game. Player two can be Gooey (1997).
- **Animal friends:** Rick, Kine or Coo waits in the rest rooms for Kirby (1995) and comes along into the fights. For
  Kirby (1997) it is Rick, Kine, Coo, Nago, ChuChu or Pitch: press X beside the friend to get on, and X again to get off.
- **Looks:** colors and widescreen for the Dream Land fights, Deluxe's outlines, and how bosses and characters are
  named, in Magolor's Settings tab.
- **Graphics:** resolutions up to 4K, widescreen up to 32:9, 60 or 30 fps, borderless and full screen.
- **General:** fast-forward, faster loading, save at any time, button remapping for controllers and keyboard.
- **Mods:** put them in the `mods` folder ([making one](docs/MODS.md)).

Some settings need a restart.

## Co-op (experimental)

Up to four players on one computer, joining as in Return to Dream Land Deluxe. All
fifteen fights of Star Allies have been won by two players in automatic tests, with help on damage. Three and four players are hardly tested. It is
experimental and has known bugs.

## Saves

Star Gauntlet Deluxe has a save of its own, a copy of yours if you have one. Your real save is not touched.
[Saves](docs/player/saves.md) has its location and backups.

## Compatibility

Tested on Windows 11 with NVIDIA RTX graphics cards. AMD and Intel cards have not been tested. The game needs about
2 GB of memory. Most fights have been tested by scripted input, and not all of them have been played by hand. Reports from other hardware
are welcome. Known gaps are listed in [Status](docs/status.md).

## Building from source

No game files are in this repository, and everything is built on your PC from your own copies. There is nothing to build by
hand: the launcher compiles itself with the C# compiler of Windows, and the game and the mods with a compiler that it downloads. The same from a
command line:

```powershell
git clone https://github.com/JR3DFUL/Star-Gauntlet-Deluxe
cd Star-Gauntlet-Deluxe
.\"Star Gauntlet Deluxe.bat"
```

[Development](docs/DEVELOPMENT.md) describes how the port of Return to Dream Land Deluxe works.

## Contributing

This project exists to bring the bosses and Kirbys of many games together, and open them up for the larger Kirby
fanbase to enjoy and build on. Pull requests are welcome. Do not add ROMs, game files, keys, saves, extracted assets or
anything generated from a game.

Claude (ew) was used as a tool to bring the project to where it is today, but contributions from
people passionate about these games are always welcome, and will always be valued over those from AI.

Do not report Star Gauntlet Deluxe issues to Kirby: Redream. Star Gauntlet Deluxe is a fork of it and is not
affiliated with any other Kirby recompilation or decompilation efforts.

## License

Star Gauntlet Deluxe is licensed under the [GPL-3.0](LICENSE), like Kirby: Redream, which is based on
TomodachiLife-recomp and ssbu-recomp.
