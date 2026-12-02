#include "Audio.h"

#include "audio/Music.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>

#include <fstream>
#include <iterator>
#include <vector>

namespace
{
constexpr int kBuffers = 4;
constexpr int kBufferFrames = 2048;

CRITICAL_SECTION g_cs;
bool g_csReady = false;
HWAVEOUT g_dev = nullptr;
HANDLE g_event = nullptr, g_thread = nullptr;
volatile bool g_running = false;
int g_devChannels = 0, g_devRate = 0;
WAVEHDR g_hdr[kBuffers];
std::vector<int16_t> g_buf[kBuffers];
MusicTrack g_track;
float g_volume = 50;

struct Lock
{
    Lock() { if (g_csReady) EnterCriticalSection(&g_cs); }
    ~Lock() { if (g_csReady) LeaveCriticalSection(&g_cs); }
};

void Fill(int i)
{
    Lock l;
    g_track.Mix(g_buf[i].data(), kBufferFrames, g_devChannels);
}

DWORD WINAPI MixThread(LPVOID)
{
    for (int i = 0; i < kBuffers; ++i)
    {
        Fill(i);
        g_hdr[i] = {};
        g_hdr[i].lpData = reinterpret_cast<LPSTR>(g_buf[i].data());
        g_hdr[i].dwBufferLength = DWORD(kBufferFrames * g_devChannels * 2);
        waveOutPrepareHeader(g_dev, &g_hdr[i], sizeof(WAVEHDR));
        waveOutWrite(g_dev, &g_hdr[i], sizeof(WAVEHDR));
    }
    while (g_running)
    {
        WaitForSingleObject(g_event, 50);
        for (int i = 0; i < kBuffers && g_running; ++i)
            if (g_hdr[i].dwFlags & WHDR_DONE)
            {
                Fill(i);
                waveOutWrite(g_dev, &g_hdr[i], sizeof(WAVEHDR));
            }
    }
    return 0;
}

void CloseDevice()
{
    if (!g_dev) return;
    g_running = false;
    SetEvent(g_event);
    if (g_thread)
    {
        WaitForSingleObject(g_thread, INFINITE);
        CloseHandle(g_thread);
        g_thread = nullptr;
    }
    waveOutReset(g_dev);
    for (int i = 0; i < kBuffers; ++i)
        if (g_hdr[i].dwFlags & WHDR_PREPARED) waveOutUnprepareHeader(g_dev, &g_hdr[i], sizeof(WAVEHDR));
    waveOutClose(g_dev);
    g_dev = nullptr;
    g_devChannels = g_devRate = 0;
}

bool OpenDevice(int channels, int rate)
{
    WAVEFORMATEX wf = {};
    wf.wFormatTag = WAVE_FORMAT_PCM;
    wf.nChannels = WORD(channels);
    wf.nSamplesPerSec = DWORD(rate);
    wf.wBitsPerSample = 16;
    wf.nBlockAlign = WORD(channels * 2);
    wf.nAvgBytesPerSec = DWORD(rate * channels * 2);
    if (waveOutOpen(&g_dev, WAVE_MAPPER, &wf, DWORD_PTR(g_event), 0, CALLBACK_EVENT) != MMSYSERR_NOERROR)
    {
        g_dev = nullptr;
        return false;
    }
    g_devChannels = channels;
    g_devRate = rate;
    for (auto& b : g_buf) b.assign(size_t(kBufferFrames * channels), 0);
    g_running = true;
    g_thread = CreateThread(nullptr, 0, MixThread, nullptr, 0, nullptr);
    return true;
}
// The device takes the track's own format; a track in another format reopens it.
void Start(WavData&& wav, bool loop)
{
    if (g_dev && (wav.channels != g_devChannels || wav.rate != g_devRate)) CloseDevice();
    const int channels = wav.channels, rate = wav.rate;
    {
        Lock l;
        g_track.Set(std::move(wav), loop);
        g_track.SetVolume(g_volume);
    }
    if (!g_dev && g_event) OpenDevice(channels, rate);
}
}  // namespace

namespace Audio
{
void Init()
{
    if (g_csReady) return;
    InitializeCriticalSection(&g_cs);
    g_csReady = true;
    g_event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
}

void Shutdown()
{
    CloseDevice();
    if (g_event) CloseHandle(g_event);
    g_event = nullptr;
    if (g_csReady) DeleteCriticalSection(&g_cs);
    g_csReady = false;
}

bool Play(const std::wstring& path)
{
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    WavData wav;
    std::string err;
    if (!ParseWav(bytes, wav, err)) return false;
    bytes.clear();
    bytes.shrink_to_fit();
    Start(std::move(wav), true);
    return true;
}

void PlayOnce(WavData&& sound)
{
    if (sound.Frames()) Start(std::move(sound), false);
}

void Stop()
{
    Lock l;
    g_track.Clear();
}

void SetVolume(float percent)
{
    Lock l;
    g_volume = percent;
    g_track.SetVolume(percent);
}

void SkipForward(double seconds)
{
    Lock l;
    g_track.SkipForward(seconds);
}

bool Available() { return g_dev != nullptr; }
}  // namespace Audio
