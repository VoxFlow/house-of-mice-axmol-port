// House of Mice: SimpleAudioEngine stand-in over ax::AudioEngine (sound_map_20261111.md). One background track
// that loops; effects tracked separately so a scene can stop its effects without touching the music. The two
// volumes are the options toggles (menus_spec section 3): 1.0 or 0.0, not persisted.
#pragma once

#include <string>

namespace Audio
{
int sfx(const std::string& name, bool loop = false);  // name without extension (.wav)
void preloadAll();  // every shipped .wav, at launch (CocosDenshion plays on time on first use)
void stopSfx(int id);
void stopAllSfx();
void fadeOutSfx(int id, float seconds);  // CDXPropertyModifierAction fade to 0, then stop
void playMusic(const std::string& file, bool restartIfSame = true);  // loops; replaces the current track
void stopMusic();
bool musicPlaying();
void setEffectsVolume(float v);
float effectsVolume();
void setMusicVolume(float v);
float musicVolume();
}  // namespace Audio
