// SoundLoader, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/SoundLoader.h"
#include "Game/CBridge.h"
#include "Game/PacManTEWindow.h"
#include "NamcoWorks/System/IO/FileDescriptor.h"
#include "NamcoWorks/System/Resources/ResourceData.h"
#include "NamcoWorks/System/Resources/ResourceItem.h"
#include "NamcoWorks/System/Resources/ResourceManager.h"

using NamcoWorks::System::Resources::ResourceItem;
using NamcoWorks::System::Resources::ResourceManager;

SoundLoader *SoundLoader::m_pInstance;

// 0x3aaa44
SoundLoader::SoundLoader() : m_Sounds(), m_nOwn(0), m_pDevice(AudioDevice::Open(&m_Mixer))
{
    m_pInstance = this;
}

// 0x3aa8b8
SoundLoader::~SoundLoader()
{
    delete m_pDevice;
    m_pInstance = nullptr;
}

// 0x2cad68
SoundLoader *SoundLoader::GetInstance()
{
    return m_pInstance;
}

// 0x370474, with the numbers from the constructor. (The game unloads the files then. The renderer may not have looked at them
// yet, so here they stay; they are small.)
void SoundLoader::LoadSounds()
{
    static const struct { int m_nSound, m_nResource; bool m_bLoop; float m_fVolume; } sounds[] = {
        { SOUND_START, 0x2c, false, 1.0f },
        { SOUND_DIE, 0x1e, false, 1.0f },
        { SOUND_EAT_CYCLE, 0x20, true, 1.0f },
        { SOUND_EAT_FAT, 0x20, true, 1.0f },
        { SOUND_SIREN, 0x27, true, 0.75f },
        { SOUND_SIREN + 1, 0x28, true, 0.75f },
        { SOUND_SIREN + 2, 0x29, true, 0.75f },
        { SOUND_SIREN + 3, 0x2a, true, 0.75f },
        { SOUND_SIREN + 4, 0x2b, true, 0.75f },
        { SOUND_THEY_MEET, 0x2d, false, 1.0f },
        { SOUND_THE_CHASE, 0x32, false, 1.0f },
        { SOUND_JUNIOR, 0x33, false, 1.0f },
        { SOUND_EAT_GHOST, 0x21, false, 1.0f },
        { SOUND_FRUIT, 0x24, false, 1.0f },
        { SOUND_EYES, 0x25, true, 1.0f },
        { SOUND_POWER, 0x26, true, 1.0f },
        { SOUND_EXTRA_LIFE, 0x23, false, 1.0f },
        { SOUND_EAT_CLOSE, 0x1f, false, 1.0f },
        { SOUND_EAT_OPEN, 0x22, false, 1.0f },
        { SOUND_FRUIT_BOUNCE, 0x34, true, 1.0f },
        { SOUND_BONUS_SCORE, 0x42, true, 1.0f },
        { SOUND_PELLET_FRUIT, 0x43, false, 1.0f },
    };
    ResourceManager *resources = ResourceManager::m_pKernelModuleInst;
    if (resources == nullptr)
        return;
    for (const auto &sound : sounds) {
        NamcoWorks::System::IO::FileDescriptor file(PacManTEWindow::GetInstance()->GetPooledResourceName(sound.m_nResource),
                                                    NamcoWorks::System::IO::FILE_TYPE_RAW);
        ResourceItem *item = resources->GetResource(file);
        if (item != nullptr && item->m_pData != nullptr)
            m_Mixer.Load(sound.m_nSound, item->m_pData->m_pData, (size_t)item->m_pData->m_nDataSize, sound.m_bLoop, sound.m_fVolume);
    }
    m_Mixer.SetPitch(SOUND_EAT_FAT, 0.7f);
}

// 0x2cad78. (In the game everyone who plays a sound looks at the options first.)
void SoundLoader::PlaySound(int sound)
{
    if (PacManTEWindow::GetInstance()->GetSoundMode() == 0 && !CBridge::GetInstance()->m_bDemo)
        m_Sounds[sound].m_eWanted = STATE_PLAYING;
}

// no function of its own in the game
void SoundLoader::PlayIfSilent(int sound)
{
    if (!IsSoundPlaying(sound))
        PlaySound(sound);
}

// 0x2cae04
void SoundLoader::StopSound(int sound)
{
    m_Sounds[sound].m_eWanted = STATE_STOPPED;
}

void SoundLoader::Eat(bool fat)
{
    StopSound(fat ? SOUND_EAT_CYCLE : SOUND_EAT_FAT);
    PlayIfSilent(fat ? SOUND_EAT_FAT : SOUND_EAT_CYCLE);
}

void SoundLoader::StopEating()
{
    StopSound(SOUND_EAT_CYCLE);
    StopSound(SOUND_EAT_FAT);
}

// 0x2cae98
void SoundLoader::StopAllSounds()
{
    for (int i = 0; i < SOUND_ALL; i++)
        StopSound(i);
}

// 0x2cbba4, with PauseSound (0x2cbb48)
void SoundLoader::PauseSounds()
{
    for (int i = 0; i < SOUND_ALL; i++) {
        if (IsSoundPlaying(i))
            m_Sounds[i].m_eWanted = STATE_PAUSED;
    }
}

// 0x2cbc5c, with ResumeSound (0x2cbc00)
void SoundLoader::ResumePausedSounds()
{
    for (int i = 0; i < SOUND_ALL; i++) {
        if (IsSoundPaused(i))
            m_Sounds[i].m_eWanted = STATE_RESUMED;
    }
}

// 0x2cb2a0
bool SoundLoader::IsSoundPlaying(int sound)
{
    return m_Sounds[sound].m_eWanted == STATE_PLAYING || m_Sounds[sound].m_eWanted == STATE_RESUMED;
}

// 0x2cb228
bool SoundLoader::IsSoundPaused(int sound)
{
    return m_Sounds[sound].m_eWanted == STATE_PAUSED;
}

// 0x2eea78: which of them are over. Without a device that plays them, their time goes by all the same.
void SoundLoader::PreUpdate(int ticks)
{
    if (m_pDevice == nullptr)
        m_Mixer.Skip(ticks);
    for (int i = 0; i < SOUND_ALL; i++) {
        if (m_Sounds[i].m_eState == STATE_PLAYING && !m_Mixer.IsPlaying(i))
            m_Sounds[i].m_eState = m_Sounds[i].m_eWanted = STATE_STOPPED;
    }
}

// 0x2eeba4
void SoundLoader::PostUpdate()
{
    for (int i = 0; i < SOUND_ALL; i++) {
        Sound &sound = m_Sounds[i];
        if (sound.m_eWanted == STATE_RESUMED) {
            m_Mixer.Resume(i);
            sound.m_eWanted = STATE_PLAYING;
        } else if (sound.m_eWanted != sound.m_eState) {
            if (sound.m_eWanted == STATE_PLAYING)
                m_Mixer.Play(i);
            else if (sound.m_eWanted == STATE_PAUSED)
                m_Mixer.Pause(i);
            else
                m_Mixer.Stop(i);
        }
        sound.m_eState = sound.m_eWanted;
    }
}

// ---------------------------------------------------------------- new: for scripts

int SoundLoader::LoadOwn(const std::string &data)
{
    int sound = SOUND_OWN + m_nOwn;
    if (sound == SOUND_ALL || !m_Mixer.Load(sound, (const unsigned char *)data.data(), data.size(), false, 1.0f))
        return -1;
    m_nOwn = m_nOwn + 1;
    return sound;
}

void SoundLoader::UnloadOwn()
{
    for (int i = 0; i < m_nOwn; i++) {
        m_Mixer.Unload(SOUND_OWN + i);
        m_Sounds[SOUND_OWN + i] = Sound();
    }
    m_nOwn = 0;
}

void SoundLoader::SetVolume(int sound, float volume)
{
    m_Mixer.SetVolume(sound, volume);
}

void SoundLoader::SetLoop(int sound, bool loop)
{
    m_Mixer.SetLoop(sound, loop);
}

void SoundLoader::SetPitch(int sound, float pitch)
{
    m_Mixer.SetPitch(sound, pitch);
}
