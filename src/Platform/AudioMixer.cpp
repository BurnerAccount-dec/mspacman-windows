#include "Platform/AudioMixer.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>

extern "C" int stb_vorbis_decode_memory(const unsigned char *data, int size, int *channels, int *rate, short **samples);

AudioMixer::AudioMixer() : m_Voices()
{
}

static unsigned int ReadNumber(const unsigned char *data, int bytes)
{
    unsigned int value = 0;
    for (int i = bytes - 1; 0 <= i; i--)
        value = value << 8 | data[i];
    return value;
}

// a .wav file, one channel of 16 bits
void AudioMixer::LoadWave(const unsigned char *data, size_t size, Voice &voice)
{
    if (size < 12 || memcmp(data + 8, "WAVE", 4) != 0)
        return;
    for (size_t at = 12; at + 8 <= size;) {
        size_t length = std::min((size_t)ReadNumber(data + at + 4, 4), size - at - 8);
        const unsigned char *chunk = data + at + 8;
        if (memcmp(data + at, "fmt ", 4) == 0 && 16 <= length) {
            int rate = (int)ReadNumber(chunk + 4, 4);
            bool known = ReadNumber(chunk, 2) == 1 && ReadNumber(chunk + 2, 2) == 1 && ReadNumber(chunk + 14, 2) == 16;
            voice.m_nRepeat = known && 0 < rate && SAMPLES_PER_SECOND % rate == 0 ? SAMPLES_PER_SECOND / rate : 0;
        } else if (memcmp(data + at, "data", 4) == 0 && voice.m_nRepeat != 0) {
            voice.m_Samples.resize(length / 2);
            for (size_t i = 0; i < voice.m_Samples.size(); i++)
                voice.m_Samples[i] = (short)ReadNumber(chunk + i * 2, 2);
            return;
        }
        at = at + 8 + length + length % 2;
    }
}

// an .ogg file. Those of the game have the same in both channels.
void AudioMixer::LoadOgg(const unsigned char *data, size_t size, Voice &voice)
{
    int channels = 0;
    int rate = 0;
    short *samples = nullptr;
    int count = stb_vorbis_decode_memory(data, (int)size, &channels, &rate, &samples);
    if (0 < count && rate == SAMPLES_PER_SECOND) {
        voice.m_nRepeat = 1;
        voice.m_Samples.resize((size_t)count);
        for (int i = 0; i < count; i++)
            voice.m_Samples[(size_t)i] = samples[i * channels];
    }
    free(samples);
}

bool AudioMixer::Load(int sound, const unsigned char *data, size_t size, bool loop, float volume)
{
    Voice voice = { std::vector<short>(), 0, loop, volume, false, 0.0, 1.0f };
    if (4 < size && memcmp(data, "RIFF", 4) == 0)
        LoadWave(data, size, voice);
    else if (4 < size && memcmp(data, "OggS", 4) == 0)
        LoadOgg(data, size, voice);
    if (voice.m_Samples.empty())
        return false;
    std::lock_guard<std::mutex> lock(m_Mutex);
    m_Voices[sound] = voice;
    return true;
}

void AudioMixer::Play(int sound)
{
    std::lock_guard<std::mutex> lock(m_Mutex);
    m_Voices[sound].m_fNext = 0.0;
    m_Voices[sound].m_bPlaying = !m_Voices[sound].m_Samples.empty();
}

void AudioMixer::Stop(int sound)
{
    std::lock_guard<std::mutex> lock(m_Mutex);
    m_Voices[sound].m_bPlaying = false;
    m_Voices[sound].m_fNext = 0.0;
}

void AudioMixer::Pause(int sound)
{
    std::lock_guard<std::mutex> lock(m_Mutex);
    m_Voices[sound].m_bPlaying = false;
}

void AudioMixer::Resume(int sound)
{
    std::lock_guard<std::mutex> lock(m_Mutex);
    m_Voices[sound].m_bPlaying = !m_Voices[sound].m_Samples.empty();
}

bool AudioMixer::IsPlaying(int sound)
{
    std::lock_guard<std::mutex> lock(m_Mutex);
    return m_Voices[sound].m_bPlaying;
}

void AudioMixer::SetVolume(int sound, float volume)
{
    std::lock_guard<std::mutex> lock(m_Mutex);
    m_Voices[sound].m_fVolume = volume;
}

void AudioMixer::SetLoop(int sound, bool loop)
{
    std::lock_guard<std::mutex> lock(m_Mutex);
    m_Voices[sound].m_bLoop = loop;
}

void AudioMixer::Unload(int sound)
{
    std::lock_guard<std::mutex> lock(m_Mutex);
    m_Voices[sound] = Voice();
}

void AudioMixer::SetPitch(int sound, float pitch)
{
    std::lock_guard<std::mutex> lock(m_Mutex);
    m_Voices[sound].m_fPitch = pitch;
}

double AudioMixer::GetLength(const Voice &voice)
{
    return (double)(voice.m_Samples.size() * (size_t)voice.m_nRepeat);
}

// the next one; with another pitch that is between two of them
float AudioMixer::GetSample(const Voice &voice)
{
    size_t index = (size_t)voice.m_fNext / (size_t)voice.m_nRepeat;
    float sample = (float)voice.m_Samples[index];
    if (voice.m_fPitch == 1.0f)
        return sample;
    size_t after = index + 1 < voice.m_Samples.size() ? index + 1 : voice.m_bLoop ? 0 : index;
    float part = (float)(voice.m_fNext / (double)voice.m_nRepeat - (double)index);
    return sample + ((float)voice.m_Samples[after] - sample) * part;
}

void AudioMixer::Mix(short *samples, int count)
{
    std::vector<float> sum((size_t)count, 0.0f);
    std::lock_guard<std::mutex> lock(m_Mutex);
    for (Voice &voice : m_Voices) {
        double length = GetLength(voice);
        for (size_t i = 0; i < sum.size() && voice.m_bPlaying; i++) {
            sum[i] += GetSample(voice) * voice.m_fVolume;
            voice.m_fNext = voice.m_fNext + (double)voice.m_fPitch;
            if (length <= voice.m_fNext) {
                voice.m_fNext = std::fmod(voice.m_fNext, length);
                voice.m_bPlaying = voice.m_bLoop;
            }
        }
    }
    for (size_t i = 0; i < sum.size(); i++)
        samples[i] = (short)std::max(-32768.0f, std::min(32767.0f, sum[i]));
}

void AudioMixer::Skip(int milliseconds)
{
    std::lock_guard<std::mutex> lock(m_Mutex);
    for (Voice &voice : m_Voices) {
        if (!voice.m_bPlaying)
            continue;
        double length = GetLength(voice);
        voice.m_fNext = voice.m_fNext + (double)milliseconds * SAMPLES_PER_SECOND / 1000.0 * (double)voice.m_fPitch;
        if (length <= voice.m_fNext) {
            voice.m_bPlaying = voice.m_bLoop;
            voice.m_fNext = voice.m_bLoop ? std::fmod(voice.m_fNext, length) : 0.0;
        }
    }
}
