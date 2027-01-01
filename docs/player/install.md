# Install

This page covers the requirements, the supported games, and how to set up, start and update Star Gauntlet Deluxe.

## Requirements

| Part | Needed |
| --- | --- |
| System | Windows 10 or 11, 64-bit |
| Graphics card | Vulkan 1.3. Tested on NVIDIA RTX cards; AMD and Intel have not been tested. |
| Disk space | About 15 GB, and about 3 GB more with Star Allies |

There is no Linux or Steam Deck build for now, and running through Proton has not been tested.

## Supported games

Star Gauntlet Deluxe does not include any game. You must supply your own copies. Other versions and changed files are
rejected.

| Game | Needed | Version | File types | Size | CRC32 |
| --- | --- | --- | --- | --- | --- |
| Kirby's Return to Dream Land Deluxe | Yes | 1.0.0, without an update | `.nsp`, `.nsz` or `.xci` | | |
| Kirby's Dream Land | Optional | USA, Europe | `.gb`, or a `.zip` that contains it | 262,144 bytes | `40f25740` |
| Kirby's Adventure | Optional | USA, Rev 1 | `.nes`, or a `.zip` that contains it | 786,448 bytes | `5ed6f221` (without the 16 bytes in front) |
| Kirby's Dream Land 2 | Optional | USA, Europe | `.gb`, or a `.zip` that contains it | 524,288 bytes | `8dc07c35` |
| Kirby's Dream Land 3 | Optional | USA | `.sfc` or `.smc`, or a `.zip` that contains it | 4,194,304 bytes | `ec8a48f6` (without the 512 bytes some copies have in front) |
| Kirby 64: The Crystal Shards | Optional | USA | `.z64`, `.n64` or `.v64`, or a `.zip` that contains it | 33,554,432 bytes | `20a1c120` (in the order of bytes that `.z64` has) |
| Kirby Star Allies | Optional | 1.0.0, without an update | `.nsp` or `.xci`, or a folder with `romfs` and `exefs` as `games/StarAllies` | | |

The two Switch games also need the **`prod.keys`** of your own console. The installer finds the file
in `%USERPROFILE%\.switch` or in an emulator's key folder. Key values are never copied or shown.

## Install Kirby: Redream

1. Open its [Releases page](https://github.com/josiahg2502-glitch/Kirby-Redream/releases/latest).
2. Download `Kirby-Redream-PC-Setup.exe`, then open it.
3. It looks for your game file and keys by itself. Choose anything it missed, then select **Install**.

The first install compiles the game and every shader for your PC. That takes about half an hour on a fast PC, and happens
once. A new graphics driver compiles the shaders again at the next start, in a few minutes.

## Set up Star Gauntlet Deluxe

1. Download [Star Gauntlet Deluxe](https://github.com/JR3DFUL/Star-Gauntlet-Deluxe/archive/refs/heads/main.zip) and extract all files.
2. Optional: make a folder named `games` in it, and put your copies of the optional games there.
3. Open `Setup Star Gauntlet.bat`. If Kirby: Redream is not in `C:\Games\KirbyRedream`, it asks for the folder. It takes about two minutes the first time, and about ten minutes longer with Star Allies.
4. Open `Play Star Gauntlet.bat`.

To add a game later, put it into `games` and open `Setup Star Gauntlet.bat` again. The normal shortcut of Kirby: Redream still
starts the normal game.

## Update

Download Star Gauntlet Deluxe again, extract it over the old folder, and open `Setup Star Gauntlet.bat`. The **Updates** entry in PC Settings
is that of Kirby: Redream and does not update Star Gauntlet Deluxe.
