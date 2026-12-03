# 8. Menus, UI and movies

Every screen outside the levels, and the interface inside them, is rebuilt from the original's code: the same images, positions,
animations, sounds and timings. The menus were compared with the original frame by frame. The movies could not be, because the
emulator that runs the original does not play video.

The screens were specified from the binary in three analysis records, kept outside this repository: the menus (start-up, menus,
loading screens, extras, movies), the in-game interface (HUD, pause menu, result screen, save) and the tutorial guides. The app
code is
`Source/Menus.cpp`, `Source/GameUI.cpp` and `Source/Guides.cpp`. All positions are the original's iPad values; the layout is
authored in iPhone points (320 by 480) and converted to the iPad canvas by the original's own factors (2.4 across, 2.1333 up).

## Start-up

| Step | Original | Port |
|---|---|---|
| Loading | The first scene shows the start-up image (the Outfit7 loading screen) with a loading bar, while two tile textures load in the background. There is no minimum time: it lasts as long as the loads | Same, with the same asynchronous loads, so on a PC it is very brief |
| Logo | A 0.25 s fade to the Delusion logo on black, held for one second, then a 0.2 s fade to the main menu | Same |
| Music | Nothing plays until the main menu starts `bgm_mainmenu.mp3` | Same |

The random generator is seeded once at launch from the clock, as the original does with `srand(time(0))`.

## Main menu

- **Search light.** A large light sprite wanders slowly behind the menu to random targets: a new target each time it arrives,
  at 0.1 s per pixel of distance.
- **Marching shadows.** Five mouse shadows cross the bottom of the screen with random gaps (3 s each), then, after a short pause,
  the cat's shadow crosses in 10 s; then the mice again in the other direction. Each frame the shadows are skewed according to their
  distance from the screen centre and fade toward their lower edge, which the port reproduces by editing the sprite's quad. The
  specification first had the mice and the cat start together; an oracle capture showed they alternate, and a missed return
  instruction in the binary explained it.
- **Buttons.** Play, Options and Extras, each with the tap sound. On the first Play of a launch with no save file the intro movie
  plays first. The Game Center score window shows the "Grand Total" (the sum of every stage's best scores) without a rank, which is
  the original's own path when Game Center is unavailable. The Outfit7 cross-promotion button and news are not built: they needed
  the publisher's servers.

## Options and extras

- **Options** has a sound and a music toggle. Each sets its volume to 1 or 0. As in the original, the setting is not saved and
  resets at the next launch. Five quick taps on the logo turn the port's aim-path hint on or off (a port addition, off by default; see
  [time and frame pacing](11-time-and-frame-pacing.md) and the [compatibility register](../technical/compatibility-register.md),
  row A5).
- **Extras** has Intro, Ending (disabled until every level of every stage is cleared), Credits and Back.

## Stage select, the door transition and level select

- **Stage select** shows four doors (living room, kitchen, sewer, cellar), one per page. A swipe of more than 50 points changes the
  page with a 0.3 s eased snap, and the stage titles cross-fade in the same time. A locked door shows a boarded cover and does
  nothing when tapped. A stage unlocks when every level of the previous stage is cleared; after a stage's last level, the screen
  scrolls to the new door in 1.5 s and the boards fade and grow away.
- **The door transition.** Tapping an unlocked door slides the doors up off screen and the floor down, in 0.25 s, revealing the
  level select of that stage underneath (the records call this the door zoom). Back slides them in again.
- **Level select** is a 4 by 5 grid of the stage's 20 levels over the stage's background map. Cleared levels show their number
  and their best cheese count (0 to 3); the next level is open; later levels are veiled. A footer shows cheese eaten out of the
  stage total, and a score window shows the "Area Total". The two total labels use HelveticaNeue-Bold as the original does; the port
  uses the font from a Mac's system font file when it is present locally (it is not distributed), otherwise Arial Bold.
- **Inter-scene loading screen.** Between menus and levels the original shows a loading screen only while a texture is not yet in
  memory, and only as long as the load takes. The port keeps this rule, so on a PC the screen does not normally appear.

Android adds one rule here: the door and level grids take a move only after the finger leaves an 8 dp slop. The original grid turns
any move into a drag, and Android reports a resting finger's drift as moves, so real taps on doors did nothing until this was
added. See [touch input](06-touch-input.md).

## In the level

- **HUD.** Reset (retry) and pause buttons at the top right, three cheese slots at the top left that light up with a sparkle as
  cheese is eaten, and the remaining mice at the bottom left, each disappearing with a short animation when its mouse is placed.
  There is no timer or score on screen. The original scales the Reset button to 1.2 and leaves the pause button at 1.0, because a
  second scale call goes to the wrong button; the port keeps that.
- **Pause menu.** A half-dark layer with Continue, Next level (enabled only if the level was cleared before and is not the very
  last), Level select and Main menu. There is no retry in it: Reset in the HUD is the retry. While the pause menu or the result
  screen is up, the game and the HUD receive no touches; an oracle run confirmed that a Reset tap and a bomb press during pause are
  ignored.
- **Result screen.** A light zooms in, the eaten cheeses and the grade text appear (passable, good, great, excellent), the three
  best scores of the level and the current score are shown, a new record blinks, and the matching jingle plays. Next continues in
  place, as the original does. On a new best score the original offered a Facebook post through an API that no longer exists; the
  port's button opens the game's Facebook page in the browser instead.
- **Tutorial guides.** The early levels show hands, bubbles and arrows (tap, swipe, aim, touch and hold, slide, smash, bounce,
  warp, cannon) and the "You have 3 mice" message. The guides sit on the map at z 12 and scroll with it; the message sits on the
  interface layer. They are driven by guide events
  from the core and never touch game state. The aim guide drives the game's own aim trace.
- **Esc or the Android back key** goes to level select, like the pause menu's Level select. The original has no back key.

## Movies

The original plays two H.264 videos (768 by 1024) with `MPMoviePlayerController` over the game view: `intro-hd` on the first Play
and from Extras, and `ending_credits-hd` for Ending, for the game-complete path and, from 18.0 seconds, for Credits. Any tap skips.
Music stops while a movie plays.

The port plays the same files through Axmol's media player:

- The video appears at full brightness at once and is removed before the fade to the next scene, as the original's video view
  sits above the 0.25 s scene fade. An earlier version faded the video in with the scene.
- Credits plays a copy of the ending video cut at exactly 18.0 s at build time. Axmol's seek lands on the previous keyframe
  (16.08 s), which showed a still frame and then a jump; test-play reported it as a stutter. The cut's first frame matches the
  original video at 18.0 s with a mean difference of 0.07. A pause, seek and resume remains as the fallback if the cut file is
  missing.

## What was compared, and what could not be

| Screen | Method | Result |
|---|---|---|
| Boot, logo, main menu with 25 s of the shadow march, options with a toggle, extras, all four stage-select pages, the door transition, the cellar level select | Oracle frame dumps against app captures, frame by frame | Match after the fixes (march order, title cross-fade sign, capture tool) (**supported**: by eye) |
| Three menu runs (stage tour, door taps, stage pages) | Scene-graph trace per frame | Remaining differences: the TrueType total labels a few pixels larger (font metrics) |
| HUD, pause, result screen | Screen pairs and the scene-graph sweep of all 80 levels | See [rendering](07-rendering-and-screen-shapes.md) |
| Kitchen and sewer level-select backgrounds | Not compared | Same code as the cellar |
| Search-light path and shadow-march gaps | Not comparable | Both use random numbers; the menus' draws are not part of the compared stream |
| Movies | No reference | The emulator stubs video playback, so the oracle skips the movies. They were checked in the app only: they play, skip and return to Extras. The full-length sync of the Credits cut has not been checked |

The Game Center rank labels, Twitter and the store button are absent, as they are in the original when the services are
unavailable or (Twitter, store) have no button in HD 1.0.3.

## See also

- [Sound](09-sound.md)
- [Saves and progression](10-saves-and-progression.md)
- [Rendering and screen shapes](07-rendering-and-screen-shapes.md)
- [Divergences](../fidelity/divergences.md)
