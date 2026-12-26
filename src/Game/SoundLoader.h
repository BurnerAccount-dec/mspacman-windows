// SoundLoader (libfmk.so, arm64): the sounds of the game. What is asked for in a frame happens at its end. The game plays
// them with a library of its own; here AudioMixer does it.
#pragma once
#include "Platform/AudioMixer.h"

class SoundLoader
{
public:
    enum {
        SOUND_START = 0x00,
        SOUND_DIE = 0x01,
        SOUND_EAT_CYCLE = 0x02,     // goes on while she eats
        SOUND_SIREN = 0x03,         // the first of five
        SOUND_THEY_MEET = 0x08,     // the scenes' music
        SOUND_EAT_GHOST = 0x09,
        SOUND_FRUIT = 0x0a,         // it is eaten
        SOUND_EYES = 0x0b,
        SOUND_POWER = 0x0c,
        SOUND_EXTRA_LIFE = 0x0d,
        SOUND_EAT_CLOSE = 0x0e,     // these two are not used by the game
        SOUND_EAT_OPEN = 0x0f,
        SOUND_THE_CHASE = 0x10,
        SOUND_JUNIOR = 0x11,
        SOUND_FRUIT_BOUNCE = 0x12,
        SOUND_BONUS_SCORE = 0x13,   // these two are for the packs' mazes
        SOUND_PELLET_FRUIT = 0x14,
        SOUND_COUNT = 0x15
    };

    SoundLoader();
    ~SoundLoader();
    static SoundLoader *GetInstance();
    void LoadSounds();
    void PlaySound(int sound);
    void PlayIfSilent(int sound);
    void StopSound(int sound);
    void StopAllSounds();
    void PauseSounds();
    void ResumePausedSounds();
    bool IsSoundPlaying(int sound);
    bool IsSoundPaused(int sound);
    void PreUpdate(int ticks);
    void PostUpdate();

private:
    enum { STATE_STOPPED, STATE_PLAYING, STATE_PAUSED, STATE_RESUMED };

    struct Sound
    {
        int m_eState;       // 0x18: STATE_, at the end of the last frame
        int m_eWanted;      // 0x1c
    };

    Sound m_Sounds[SOUND_COUNT];
    AudioMixer m_Mixer;
    AudioDevice *m_pDevice;

    static SoundLoader *m_pInstance;
};
