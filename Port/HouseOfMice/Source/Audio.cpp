// House of Mice: see Audio.h.
#include "Audio.h"

#include <unordered_set>

#include "audio/AudioEngine.h"
#include "axmol.h"
#include <memory>

using ax::AudioEngine;

namespace
{
int g_music = AudioEngine::INVALID_AUDIO_ID;
float g_fxVol = 1.0f, g_musicVol = 1.0f;
std::unordered_set<int> g_fx;
std::string g_musicFile;
}  // namespace

namespace Audio
{
int sfx(const std::string& name, bool loop)
{
    const int id = AudioEngine::play2d(name + ".wav", loop, g_fxVol);
    if (id != AudioEngine::INVALID_AUDIO_ID)
    {
        g_fx.insert(id);
        if (!loop) AudioEngine::setFinishCallback(id, [](int i, std::string_view) { g_fx.erase(i); });
    }
    return id;
}

// CocosDenshion's playEffect: loads the buffer synchronously on first use (a hitch, but the sound starts on time);
// Axmol's play2d loads an uncached file asynchronously, so the first play of each effect started late (audit
// 2026-11-30). Every shipped .wav is preloaded once at launch.
void preloadAll()
{
    auto fu = ax::FileUtils::getInstance();
    const std::string dir = fu->fullPathForFilename("sfx_button_tap.wav");
    if (dir.empty()) return;
    const std::string base = dir.substr(0, dir.find_last_of("/\\") + 1);
    for (const auto& f : fu->listFiles(base))
        if (f.size() > 4 && f.compare(f.size() - 4, 4, ".wav") == 0)
            AudioEngine::preload(f.substr(f.find_last_of("/\\") + 1));
}

void stopSfx(int id)
{
    AudioEngine::stop(id);
    g_fx.erase(id);
}

void fadeOutSfx(int id, float seconds)
{
    if (id == AudioEngine::INVALID_AUDIO_ID) return;
    if (seconds <= 0.0f)
    {
        stopSfx(id);
        return;
    }
    // linear fade like the original's CDXPropertyModifierAction (curve 0), stepped by the scheduler
    const float start = AudioEngine::getVolume(id);
    auto t            = std::make_shared<float>(0.0f);
    const std::string key = "hom_fade_" + std::to_string(id);
    ax::Director::getInstance()->getScheduler()->schedule(
        [id, start, seconds, t, key](float dt) {
            *t += dt;
            const float k = *t >= seconds ? 0.0f : 1.0f - *t / seconds;
            if (g_fx.count(id)) AudioEngine::setVolume(id, start * k);
            if (k <= 0.0f)
            {
                stopSfx(id);
                ax::Director::getInstance()->getScheduler()->unschedule(key, ax::Director::getInstance());
            }
        },
        ax::Director::getInstance(), 0.0f, false, key);
}

void stopAllSfx()
{
    for (int id : g_fx) AudioEngine::stop(id);
    g_fx.clear();
}

void playMusic(const std::string& file, bool restartIfSame)
{
    if (!restartIfSame && g_musicFile == file && musicPlaying()) return;
    stopMusic();
    g_music     = AudioEngine::play2d(file, true, g_musicVol);
    g_musicFile = file;
}

void stopMusic()
{
    if (g_music != AudioEngine::INVALID_AUDIO_ID) AudioEngine::stop(g_music);
    g_music = AudioEngine::INVALID_AUDIO_ID;
}

bool musicPlaying()
{
    return g_music != AudioEngine::INVALID_AUDIO_ID && AudioEngine::getState(g_music) == AudioEngine::AudioState::PLAYING;
}

void setEffectsVolume(float v)
{
    g_fxVol = v;
    for (int id : g_fx) AudioEngine::setVolume(id, v);
}

float effectsVolume() { return g_fxVol; }

void setMusicVolume(float v)
{
    g_musicVol = v;
    if (g_music != AudioEngine::INVALID_AUDIO_ID) AudioEngine::setVolume(g_music, v);
}

float musicVolume() { return g_musicVol; }
}  // namespace Audio
