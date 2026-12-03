# 9. Sound

The port plays the original's own sound files, at the same moments and in the same order. For gameplay, "the same moments" is
checked against the original: every sound call the original makes during a recorded run is logged in the emulator and compared
with the port, tick by tick and in order.

## The sound map

The sound map, an analysis record kept outside this repository, lists every sound call in HD 1.0.3, read from the binary: the function, the trigger in game terms,
the file and how it is chosen, whether it loops, and what stops it. In summary:

| Group | Calls | Examples |
|---|---|---|
| Gameplay (G1-G24) | 24 call sites | mouse appears (one of two files at random), roll (one of two), bounce off the map edge (one of three), wall and brick hits, obstacle breaks, explosion and death, electric shock (one of three), cat mocking and dying (one of three), cheese eaten, warp in and out, cannon load, fuse, rotate and fire, spike hit and turn, level failed |
| Loops | 3 | magnet pull, fan, cannon fuse: started when the first object enters the range or the fuse lights, stopped with a fade when it ends or the object is destroyed |
| Music | 2 tracks | `bgm_mainmenu.mp3` for every menu, `bgm_game_01.mp3` in levels; both loop |
| Menus and results | button tap, stage tap, stage unlocked, three clear jingles by cheese count, new record or plain score | |

Random choices (which of two roll sounds, which of three bounce sounds) use the game's `rand()` at fixed call sites, so they are
part of the random stream the core reproduces bit for bit (see [the simulation core](04-simulation-core.md)).

Three files are never referenced: `sfx_box_break`, `sfx_mouse_roll03` and `sfx_mouse_roll04`.

Two details in the original look like features but do nothing, and the port keeps them that way: the "fade-in" passed to the
looping sounds starts from full volume, so it has no audible effect, and several hits play two sounds at once (an entity's
collision sound and the bomb's bounce sound).

## CocosDenshion and how the port stands in for it

The original uses CocosDenshion, cocos2d's audio library, in three ways:

- **`playEffect:`** for one-shot effects, at default pitch, pan and gain. The game never keeps the returned id, so it cannot stop
  these sounds.
- **Sound sources** (`soundSourceForFile:` and `CDSoundSource`) through `-[Entity playSound:loop:fadeInDur:]` and
  `stopSound:fadeoutDur:discardRunningActions:`, for the sounds an object holds: loops and the Tesla charge and discharge. A
  destroyed object fades its remaining sources out over 0.3 s.
- **`playBackgroundMusic:`** for the single looping music track. Menu scenes start the menu music only if no music is playing, so
  it carries on across menu screens.

At start-up the original sets the mixer to 22,050 Hz and the audio manager to "effects, plus music if no other audio is playing"
and "stop on resign".

`Source/Audio.cpp` is a small stand-in for this API over Axmol's `AudioEngine`: one looping music track, effects tracked apart
from it, a linear fade-out stepped by the scheduler (the original's fade curve 0), and the two option volumes. The Presenter
replays the core's sound events through it. Two engine differences needed care:

- **First play on time.** CocosDenshion loads an effect synchronously the first time it plays (a hitch, but on time). Axmol loads
  an uncached file in the background, so the first play of each effect started late. The port preloads every sound at launch.
- **Volumes.** As in the original, sound and music are each on or off (volume 1 or 0) and are not saved.

## Files: CAF to WAV

The 45 `.caf` files are AIFF PCM inside, 16-bit big-endian, mono, at 20,990 to 22,050 Hz. `Tools/prepare_assets.py`
converts each to a 16-bit little-endian WAV with ffmpeg at its own sample rate; PCM to PCM, so no sample is lost. The project's
acceptance rule is that the decoded samples are identical; the conversion script itself does not re-check them (**supported**).
The two MP3 music files are used as shipped. The originals are in `Original/HD_1.0.3`; at build time the script converts
the CAF files and copies the MP3s.

## How sound was compared

The emulator needed two changes to be a reference for sound (see [the oracle](03-the-oracle.md)):

- **AIFF decoding.** Stock touchHLE could not decode these files, so `soundSourceForFile:` returned nothing and the game kept
  asking for sources it would have held on an iPad (Tesla, fan, magnet, cannon). That changed its sound calls. The fork decodes the
  PCM, and the game then holds its sources as on iOS (register O8).
- **Sound-call log.** The fork reads the arguments at each audio message send and writes a `SOUND` line per call (tick, class,
  selector, arguments). It logs only (register O7).

The core's headless runner writes the same lines. `sound_diff.py` (a development tool, like the runner not included in this
repository) normalises both into effect, source (with loop and
fade), stop, music and music-stop calls and compares them **in order within each tick**. It also checks that every effect the
original played used default pitch, pan and gain (all 4,434 recorded calls did), fails on any selector it does not know, requires
both traces to be complete, and reports no coverage rather than a pass when a run has no calls. An earlier version compared each
tick's calls as an unordered set; an independent review with planted faults found that, and the ordered version then exposed one
real fault: the port played the cannon's fire sound before stopping the fuse loop. It was fixed.

Results: in every recorded run the comparison covers (one input per level for all 80 levels, the rail-drag, interface and
next-level runs) the sound calls are identical (**proven** for those inputs).

What the comparison does not cover:

- **Sound as heard.** The check compares calls, not audio output. Mixing, latency and volume on each platform were judged by ear
  in test-play only.
- **Menu and result sounds.** These are played by the app, not the core, so `sound_diff` does not see them. They follow the sound
  map and were checked by hand.
- **Music across scenes.** Start and stop of the menu music outside levels follow the specification; there is no trace comparison
  for it.

## Android audio and app lifecycle

On Android and Windows the same `Audio.cpp` code runs on Axmol's audio engine. The APK stores the sound and music files
uncompressed. When the app goes to the background the port pauses all audio and resumes it on return.

The original handles this through CocosDenshion: "stop on resign", and on return it resumes the music unless a movie is playing.
Whether an effect that was playing at the moment of an interruption behaves the same way has not been compared (**inferred** to be
a minor difference). The owner played the whole game on a 32-bit phone (Android 13, armeabi-v7a) and reported no bug, but there is no
recorded audio check on Android.

## See also

- [Menus, UI and movies](08-menus-ui-and-movies.md)
- [Platforms](12-platforms.md)
- [Oracle and traces](../technical/oracle-and-traces.md)
- [Verification tools](../technical/verification-tools.md)
