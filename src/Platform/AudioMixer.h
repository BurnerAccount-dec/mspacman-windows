// Plays the game's sounds: AudioMixer adds up those that play, and AudioDevice sends the sum to the speakers.
#pragma once
#include <cstddef>
#include <mutex>
#include <vector>

class AudioMixer
{
public:
    enum { SAMPLES_PER_SECOND = 44100, SOUNDS = 0x20 };

    AudioMixer();
    bool Load(int sound, const unsigned char *data, size_t size, bool loop, float volume);  // false for a kind it does not know
    void Play(int sound);       // from its beginning
    void Stop(int sound);
    void Pause(int sound);
    void Resume(int sound);
    bool IsPlaying(int sound);
    void Mix(short *samples, int count);    // one channel
    void Skip(int milliseconds);            // as if it had been heard

private:
    struct Voice
    {
        std::vector<short> m_Samples;
        int m_nRepeat;      // how often each of them comes, for a sound with fewer in a second
        bool m_bLoop;
        float m_fVolume;
        bool m_bPlaying;
        size_t m_nNext;     // counted with the repeats
    };

    void LoadWave(const unsigned char *data, size_t size, Voice &voice);
    void LoadOgg(const unsigned char *data, size_t size, Voice &voice);

    Voice m_Voices[SOUNDS];
    std::mutex m_Mutex;     // the device asks for samples from a thread of its own
};

class AudioDevice
{
public:
    static bool m_bDisabled;    // for the tests, which are not to be heard

    static AudioDevice *Open(AudioMixer *mixer);    // null where nothing can be played
    virtual ~AudioDevice() {}
};
