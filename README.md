# CTR: Crash Team Racing Revamped

Play *CTR: Crash Team Racing* on your PC, from your own PlayStation disc.

![Crash and Cortex race through Coco Park](docs/media/coco-park.jpg)

## What the port adds

- **Widescreen.** The view is wider and shows more of the level. Nothing is stretched.
- **60 fps.** The original runs at 30; the frames in between are drawn from the game's own movement.
- **Sharper picture.** 3D is drawn at up to 8 times the original resolution.
- **Quick save and quick load** in play, with F5 and F9.
- **Two to four players.** Each has their own controller, and one can take the keyboard.
- **Your own buttons on screen.** The game's button pictures show the key or controller button you have set.
- **No waiting for the disc.** The game's own loading waits are cut short.
- **Autosave and Continue.** Adventure mode saves by itself each time you come back to the open world, and Continue at
  the top of the menu picks up from there. The saves you make yourself are kept separately.
- **One list of saves.** Every save and autosave with its place and time. Nothing asks about a memory card.
- **Speed up.** The game runs two, three or four times as fast while a key is held.
- **Touch controls** with buttons made for the game, shown at the first touch.
- **Steady 3D.** Textures stay straight and edges still; one switch in the menu brings the console's look back.
- **Updates itself.** The menu says when a newer version is out, and installs it when you ask. On Windows and Linux.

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

Play with a controller, the keyboard or a touch screen. OPTIONS, in the main menu and in the pause menu, opens the
port's own menu, which holds the picture, sound and saves. Esc pauses. F11 switches full screen. Every
key and button can be changed in that menu, under Controls.

| Action | Keyboard | Controller |
|---|---|---|
| Drive | W or Up | Right trigger or A |
| Brake and reverse | S or Down | Left trigger; X brakes |
| Steer | A D or Left Right | Left stick or d-pad |
| Hop, hold to slide | Space | Right bumper |
| Boost during a slide | Shift | Left bumper |
| Use Item | E or Left Ctrl | B |
| Throw Item Ahead, Behind | R, Q | B with up or down |
| Look Behind | C | Press the right stick |
| Change Camera | V | View |
| Map or Speed, Skip Talk | M or Tab | Y |
| Pause | Esc, P | Menu |
| Speed the game up | The key left of 1, held | None until you set one |
| Quick save, quick load | F5, F9 | None until you set one |
| Confirm, Back | Enter, Backspace | A, X or Y |

On a touch screen: a stick on the left; gas, which stays on after a tap, brake, hop, boost and item on the right. The
buttons come at the first touch, stand clear of the gauges on a wide phone, and can be moved and resized in the menu.

[docs/controls.md](docs/controls.md) says why they are where they are.

## Screenshots

Pictures in widescreen with the resolution raised.

| Hot Air Skyway | Tiger Temple | Dragon Mines |
|---|---|---|
| ![Crash and Coco side by side under a purple airship](docs/media/hot-air-skyway.jpg) | ![Crash chases Cortex past item crates in the rain](docs/media/tiger-temple.jpg) | ![Four karts on the way down into the mine](docs/media/dragon-mines.jpg) |

## Known problems

In v0.5.3, the current release:

- **Only a small part has been played.** Single-player Arcade races and Time Trial load and can be driven, and
  Adventure mode reaches its first area. No championship or adventure has been finished in this port yet.
- **Playing with several controllers has been tried only with simulated ones**, not with real ones.
- In widescreen, some scenery at the left and right edges is missing when a wall is close, for example at the first
  corner of Cortex Castle. Setting the picture to 4:3 avoids it.
- The touch controls have been tried only on a PC, not on a real touch screen.
- The macOS version starts on an Apple silicon Mac, but has not been played there.

Something wrong? Press B in the game, or choose Report a problem in the menu. Write what is wrong and press Save. Then open the folder it
shows and attach `bug-report.zip` to a [new issue](https://github.com/SomeoneIsWorking/psx-crash-team-racing/issues/new). After a crash, the port
packs such a report by itself at the next start, in the same `bug-reports` folder. Nothing is sent on its own. The zip holds
pictures of the game, the buttons pressed since the start and the memory card, and no copy of the game.

## Thanks

To Darkfirewolf12 on Quiver, for reporting the frame drops on a Steam Deck.

## For developers

The port is C++ on [psxport](https://github.com/SomeoneIsWorking/psxport). [docs/development.md](docs/development.md)
says how to build it, how it works and where everything is.

## Credits

Button pictures by Kenney (www.kenney.nl). Button Icons and Controls by Zacksly (CC BY 3.0, https://zacksly.itch.io), made into a font.

## Legal

The code's licence is in [LICENSE](LICENSE). The menu's fonts, Caesar Dressing and Goldman, are under the SIL Open Font
License 1.1 (`assets/menu/*-OFL.txt`).

This is a fan project, not affiliated with or endorsed by the owners of the game, who hold all rights to it.

Built with AI assistance (Claude and other LLMs).
