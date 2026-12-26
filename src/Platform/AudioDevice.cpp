// The Windows part of the sound: a thread that keeps four short buffers filled.
#include "Platform/AudioMixer.h"

bool AudioDevice::m_bDisabled;

#ifdef _WIN32
#include <windows.h>
#include <mmsystem.h>

class WaveOutDevice : public AudioDevice
{
public:
    explicit WaveOutDevice(AudioMixer *mixer) : m_pMixer(mixer), m_hWaveOut(nullptr), m_hThread(nullptr), m_bStop(false), m_Headers()
    {
        m_hEvent = CreateEventA(nullptr, FALSE, FALSE, nullptr);
    }

    ~WaveOutDevice() override
    {
        m_bStop = true;
        SetEvent(m_hEvent);
        if (m_hThread != nullptr) {
            WaitForSingleObject(m_hThread, INFINITE);
            CloseHandle(m_hThread);
        }
        if (m_hWaveOut != nullptr) {
            waveOutReset(m_hWaveOut);
            for (WAVEHDR &header : m_Headers)
                waveOutUnprepareHeader(m_hWaveOut, &header, sizeof(header));
            waveOutClose(m_hWaveOut);
        }
        CloseHandle(m_hEvent);
    }

    bool Start()
    {
        WAVEFORMATEX format = {};
        format.wFormatTag = WAVE_FORMAT_PCM;
        format.nChannels = 1;
        format.nSamplesPerSec = AudioMixer::SAMPLES_PER_SECOND;
        format.wBitsPerSample = 16;
        format.nBlockAlign = 2;
        format.nAvgBytesPerSec = AudioMixer::SAMPLES_PER_SECOND * 2;
        if (waveOutOpen(&m_hWaveOut, WAVE_MAPPER, &format, (DWORD_PTR)m_hEvent, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) {
            m_hWaveOut = nullptr;
            return false;
        }
        for (int i = 0; i < BUFFERS; i++) {
            m_Headers[i].lpData = (LPSTR)m_Samples[i];
            m_Headers[i].dwBufferLength = sizeof(m_Samples[i]);
            waveOutPrepareHeader(m_hWaveOut, &m_Headers[i], sizeof(WAVEHDR));
            m_Headers[i].dwFlags |= WHDR_DONE;
        }
        m_hThread = CreateThread(nullptr, 0, Run, this, 0, nullptr);
        return m_hThread != nullptr;
    }

private:
    enum { BUFFERS = 4, BUFFER_SAMPLES = 512 };

    AudioMixer *m_pMixer;
    HWAVEOUT m_hWaveOut;
    HANDLE m_hEvent;        // a buffer is over
    HANDLE m_hThread;
    volatile bool m_bStop;
    WAVEHDR m_Headers[BUFFERS];
    short m_Samples[BUFFERS][BUFFER_SAMPLES];

    static DWORD WINAPI Run(void *parameter)
    {
        WaveOutDevice *device = (WaveOutDevice *)parameter;
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
        for (int next = 0; !device->m_bStop;) {
            if ((device->m_Headers[next].dwFlags & WHDR_DONE) == 0) {
                WaitForSingleObject(device->m_hEvent, 100);
                continue;
            }
            device->m_pMixer->Mix(device->m_Samples[next], BUFFER_SAMPLES);
            device->m_Headers[next].dwFlags &= ~(DWORD)WHDR_DONE;
            if (waveOutWrite(device->m_hWaveOut, &device->m_Headers[next], sizeof(WAVEHDR)) != MMSYSERR_NOERROR) {
                // the speakers are gone; the sounds go on unheard, and the next try is as much later
                device->m_Headers[next].dwFlags |= WHDR_DONE;
                Sleep(BUFFER_SAMPLES * 1000 / AudioMixer::SAMPLES_PER_SECOND);
            }
            next = (next + 1) % BUFFERS;
        }
        return 0;
    }
};

AudioDevice *AudioDevice::Open(AudioMixer *mixer)
{
    if (m_bDisabled)
        return nullptr;
    WaveOutDevice *device = new WaveOutDevice(mixer);
    if (device->Start())
        return device;
    delete device;
    return nullptr;
}
#else
AudioDevice *AudioDevice::Open(AudioMixer *)
{
    return nullptr;
}
#endif
