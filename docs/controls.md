# Crash Team Racing's controls

What the player does, and why each action sits where it does on keyboard, controller and touch screen. The keys are
`game/input/controls.cpp`; every one can be changed in the port's menu (Options, Controls). Sources: the published button list
([psxdatacenter, SCUS-94426](https://psxdatacenter.com/games/U/C/SCUS-94426.html)) and the decomp (`VehPhysProc.c`, `RECTMENU.c`).

## From moment to moment

The player drives a kart round a track against seven others, picks up items and uses them.

- **All the time:** the gas, held for the whole race, and steering.
- **Many times a lap:** the powerslide. Hop with one of the two hop buttons and keep it held while steering: the kart slides. Tap the
  *other* hop button up to three times when the exhaust turns black, and each tap is a boost. So one race has the gas held, one hop held, the
  other tapped and the stick steering, all at once. The controls stand or fall with this.
- **Often:** hop, also over a crest for a jump boost; use an item, forwards or backwards.
- **Now and then:** brake, look behind before dropping an item.
- **Seldom:** change the camera, the map or speedometer, pause.

| action | button | held or tapped | with what |
|---|---|---|---|
| Drive | Cross | held all race | everything |
| Steer | left, right | held | everything |
| Brake and reverse | Square, Down with it to reverse | held | steering; Cross and Square together turn on the spot |
| Hop, Slide | R1 (L1 does the same) | held to slide | Drive, Steer |
| Slide Boost | the other of the two | tapped, three times | the held one, Drive, Steer |
| Use Item | Circle | tapped | Drive; Up throws it ahead, Down behind |
| Look Behind | R2 | held | Drive |
| Change Camera | L2 | tapped | - |
| Map or Speed, Skip Talk | Triangle | tapped | - |
| Pause | Start | tapped | - |

The camera follows the kart. Menus use the directions, Cross or Circle to choose and Square or Triangle to go back.

## Keyboard

| action | keys | why there |
|---|---|---|
| Drive | W, Up | what every PC racer uses for the gas |
| Brake and Reverse | S, Down | the same; one key does the original's Square and Down |
| Steer | A D, Left Right | |
| Hop, Slide | Space | the thumb is free of the four driving keys and can hold it |
| Hop, Slide Boost | Left Shift, Right Shift | the little finger taps it while the thumb holds Space; either may hold and the other tap |
| Use Item | E, Left Ctrl | beside W |
| Throw Item Ahead, Behind | R, Q | one key for what is Circle with Up or Down held |
| Look Behind | C | |
| Change Camera | V | |
| Map or Speed, Skip Talk | M, Tab | |
| Pause | Esc, P | Esc also closes the pause menu |
| Skip the logos | Esc, Enter, Space | A, B or Start on a controller too; the corner names Enter while one begins |
| Confirm | Enter | menus answer Cross, not Start, so Enter is not Pause |
| Back | Backspace | Triangle, which the screens name for it; Square goes back too, but would brake |
| Speed Up | the key left of 1 | held, or on and off if the options say so; Tab, which other games have for it, is the map here |
| Quick Save, Quick Load | F5, F9 | apart from the game's own saves; also on the menu's Saves page |

**W and S mean two things**, as in any PC racer: gas and brake in a race, up and down in a menu. The game's own buttons for these differ,
so the port decides by what the game is doing (`DriveKeys`): Cross, and Square with Down, while a kart is driven, Up and Down
otherwise. A key held when the pause menu opens moves nothing in it until it is pressed again. In a hint or a talk W is Up and does not
choose anything.

## Controller

**Right trigger drives, left trigger brakes and reverses.** A still drives and X still brakes, as on the original. The bumpers hop and boost,
as L1 and R1 did, B uses an item, Y is the map, View changes the camera, pressing the right stick looks behind and Menu pauses. What moved from the
original: Look Behind and Change Camera, which were on R2 and L2. In menus A chooses, X or Y goes back, and the right trigger is A too.

## Touch screen

A stick stands where the left thumb lands and steers. Around the right thumb:

- **Drive stays on after a tap** and goes off with the next: a thumb that held it for a whole race could do nothing else. A longer press lets go with
  the finger. Pressing Brake while it is on brakes.
- **Hop** is the largest, under the thumb, which holds a slide. **Slide Boost** is above it, where the right forefinger comes down from the edge of
  the phone: a finger stays with the button it landed on, so a boost in a slide takes a second one.
- Use Item stands beside Hop; hold the stick forward or back to throw it that way. Brake is above Slide Boost.
- In menus Confirm stands where Drive was and Back where Brake was; the stick moves. Skip comes up beside Pause while the mask talks in a hub.
- Map and Look Behind are off until the player adds them under Move Touch Buttons.

The controls stand in the margins beside the 4:3 picture of a wide phone, and the game's gauges stay at their 4:3 place while the controls
show, so neither covers the other.

## Two players and more

Up to four people race and battle, each with a controller, on a split screen. The first controller plays as player 1 together with the keyboard;
every further one joins as the next player with its first press of a button, and the main menu offers the races there are controllers for. The
triggers drive and brake for every player.

With "Keyboard plays with: Nobody" on the Controls page, the keyboard (and the touch buttons) is player 1 alone and the controllers are
players 2 to 4, so two people need one controller. Two people on one keyboard are not offered.

## The game's prompts

The pictures of buttons in the game's texts show the key or button that is set, for the device used last: Triangle, which leaves a
screen, reads Backspace. The masks' hints that write a button's name ("press the R1 button") name the key instead. A PlayStation
controller keeps the original pictures. On a touch screen the keyboard's keys show until psxport has pictures of the touch buttons.
