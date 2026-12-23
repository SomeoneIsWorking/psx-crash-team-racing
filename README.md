# CTR: Crash Team Racing Revamped

Play *CTR: Crash Team Racing* on your PC, from your own PlayStation disc.

## What the port adds

- **Widescreen.** The view is wider and shows more of the level. Nothing is stretched.
- **60 fps.** The original runs at 30; the frames in between are drawn from the game's own movement.
- **Sharper picture.** 3D is drawn at up to 8 times the original resolution.
- **No waiting for the disc.** The game's own loading waits are cut short.

## What you need

A disc image of the game. No game files come with the download.

| Game | Version | Disc | CRC32 |
|---|---|---|---|
| CTR: Crash Team Racing | USA | `SCUS_944.26` | `9A742438` |

Other regions and revisions are refused. The image can be a `.chd` or a `.bin`/`.cue`. The CRC32 is that of the disc's
raw data track, the `.bin` file; a `.chd` file has a different one.

## Play

1. Download the file for your system from the [latest release](https://github.com/SomeoneIsWorking/psx-crash-team-racing/releases/latest):

   | System | File |
   |---|---|
   | Windows 10 or 11, 64-bit | `-windows-x86_64.zip`: unpack it and open the `.exe` |
   | Linux, 64-bit, Steam Deck included | `.AppImage`: make it executable and open it |
   | macOS 13.3 or later | `-macos-arm64.zip` for Apple silicon, `-macos-x86_64.zip` for Intel: unpack it and open the app; macOS asks you to allow it the first time |

2. The first screen asks for your disc image. Choose it once; the program remembers it.

   It needs a graphics card with Vulkan support.

Play with a controller or the keyboard. Esc opens the port's own menu, with the picture settings and the options
above; F11 switches full screen.

| PlayStation button | Key |
|---|---|
| D-pad | Arrow keys or W A S D |
| Cross, Circle, Square, Triangle | K, L, J, I |
| L1, R1, L2, R2 | Q, E, 1, 3 |
| Start, Select | Enter, Right Shift or Tab |

## Known problems

In v0.3.0, the current release:

- **Only a small part has been played.** Single-player Arcade races load and can be driven, and Adventure mode reaches
  its first hub. No championship or adventure has been finished in this port yet.
- **A second controller probably does not work yet**, so expect single player only.
- In widescreen, some scenery at the left and right edges is missing.
- There is no autosave yet; the game saves to its own memory card as the original does.
- The macOS version starts on an Apple silicon Mac, but has not been played there.

Press B in the game to save a report of what went wrong, or [open an
issue](https://github.com/SomeoneIsWorking/psx-crash-team-racing/issues).

## For developers

The port is C++ on [psxport](https://github.com/SomeoneIsWorking/psxport). [docs/development.md](docs/development.md)
says how to build it, how it works and where everything is.

## Legal

The code's licence is in [LICENSE](LICENSE).

This is a fan project, not affiliated with or endorsed by the owners of the game, who hold all rights to it.

Built with AI assistance (Claude and other LLMs).
