#pragma once
// The CRI Movie sample sound output for the PC (hand header, docs/Overrides.csv): an XAudio2 source
// voice of six float channels, fed three buffers ahead by a thread from the movie's sample callback.
#include "ExternalLibraries/cri/dev_libs/CriBase2/src/CriHeap/CriAllocator.h"
#include "ExternalLibraries/cri/dev_libs/CriMovie/src/CriMvEasy/CriMvSoundInterface.h"
#include <stddef.h>
#include <windows.h>

struct IXAudio2SourceVoice;

// base CriAllocator at +0x4
class CriSmpMvSoundPc : public CriMvSoundInterface, public CriAllocator
{
public:
	// the movie's samples: the planes filled (up to the samples asked for), the samples given back
	typedef unsigned int (*SampleCallbackFn)(void* object, unsigned int channels, float** planes, unsigned int samples);

	enum
	{
		kChannels = 6,          // the voice's channels
		kSamples = 0x400,       // the samples in a buffer
		kBuffers = 3,           // the buffers kept queued
		kBufferFrames = 0x1000, // the frames in a buffer
		kPcmFormat_Float32 = 0  // CriMvSoundInterface::PcmFormat MVEASY_PCM_FLOAT32
	};

	CriSmpMvSoundPc();

	virtual int Create(void*, unsigned int, unsigned int) override; // 0x004DDEC0
	virtual void Release() override; // 0x004DE020
	virtual int GetPcmFormat() override; // slot 2, 0x0045FC10 (folded on PC: "return 0")
	virtual void SetCallback(void*, void*) override; // 0x004DE090
	virtual void SetCallbackGetSint16PcmData(void*, void*) override; // slot 4, 0x0079C370 (folded on PC: empty)
	virtual void Start() override; // 0x004DE130
	virtual void Stop() override; // 0x004DE170
	virtual int GetStatus() override; // 0x004DE0B0
	virtual void Pause(int) override; // 0x004DE1B0
	virtual void GetTime(unsigned long long*, unsigned long long*) override; // 0x004DE0C0
	virtual ~CriSmpMvSoundPc(); // 0x004DDCD0
	virtual void Destroy(); // 0x004DDE90
	virtual void SetVolume(float); // 0x004DE1F0
	virtual float GetVolume(); // 0x004DE220
	virtual void SetFrequency(unsigned int); // 0x004DE250
	virtual unsigned int GetFrequency(); // 0x004DE2D0

	IXAudio2SourceVoice* m_voice;                       // +0x4
	float m_planes[kChannels][kSamples];                // +0x8      the callback's channel planes
	float m_buffers[kBuffers][kBufferFrames][kChannels]; // +0x6008   the interleaved frames submitted
	unsigned int m_nextBuffer;                          // +0x4E008
	CRITICAL_SECTION m_lock;                            // +0x4E00C
	int m_lockMade;                                     // +0x4E024
	HANDLE m_thread;                                    // +0x4E028  the feeder
	int m_stop;                                         // +0x4E02C  the feeder told to stop
	unsigned int m_channels;                            // +0x4E030  the movie's channels
	int m_paused;                                       // +0x4E034
	unsigned __int64 m_played;                          // +0x4E038  the samples played
	unsigned __int64 m_rate;                            // +0x4E040  the sample rate
	int m_playing;                                      // +0x4E048
	SampleCallbackFn m_callback;                        // +0x4E04C
	void* m_callbackObject;                             // +0x4E050
};

extern "C"
{
	extern _criheap_struct* g_criSmpMv_Heap;                          // 0x00E99918
}
int criSmpMvSoundPc_Initialize();                                       // 0x004DDD90
CriSmpMvSoundPc* criSmpMvSoundPc_Create();                            // 0x004DDE30
int criSmpMvSound_InitializeDevice();                                   // 0x004DE790
void criSmpMvSound_FinalizeDevice();                                    // 0x004DE800
