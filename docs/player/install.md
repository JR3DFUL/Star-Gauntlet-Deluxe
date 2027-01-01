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

The two Switch games also need the **`prod.keys`** of your own console. The launcher finds the file
in `%USERPROFILE%\.switch` or in an emulator's key folder, or you choose it. Key values are never copied or shown.

## Install

1. Download [Star Gauntlet Deluxe](https://github.com/JR3DFUL/Star-Gauntlet-Deluxe/archive/refs/heads/main.zip) and extract the whole ZIP, for example to `C:\Games`.
2. Open `Star Gauntlet Deluxe.bat`. If Windows warns about a file from the internet, choose **More info**, then **Run anyway**.
3. On a new PC, select **Get Started** once. It downloads Python, which stays in this folder.
4. Choose your copy of Return to Dream Land Deluxe and your `prod.keys`. It looks for both by itself as well. Choose any of the optional games, or drop the files on the window.
5. Select **Install**.

The first install downloads its tools, then compiles the game and every shader for your PC. That takes about 40 minutes on a fast PC, and
happens once. Star Allies adds about 20 minutes. If you stop it, or something goes wrong, it goes on from there the next time.

| File | What happens to it |
| --- | --- |
| Older games | Copied into the folder `games` |
| Return to Dream Land Deluxe, Star Allies | Read where they are, and unpacked once |
| `prod.keys` | Read where they are, never copied |

If you already have Kirby: Redream in `C:\Games\KirbyRedream`, the launcher uses it, and only the boss rush is set up. Its own shortcut still starts the
normal game.

## Add a game later

Open the launcher, choose the file, and select **Add the Game**.

## Update

The launcher looks for a new version when it opens, and shows **Update** when there is one. Your games, saves and settings stay. After an update
it may have to set up the boss rush again, which takes up to a quarter of an hour.

## If something goes wrong

**Open Log** shows what happened. The file is `build\logs\launcher.log`. Do not post keys or game files in a report.
