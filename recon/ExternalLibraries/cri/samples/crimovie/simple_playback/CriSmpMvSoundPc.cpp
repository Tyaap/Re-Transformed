// beside it in the image (decomp/_unsorted/sub_004D0000.cpp).
// The CRI Movie sample sound output for the PC: an XAudio2 source voice fed by a thread.
//
// Names other than the class's are descriptive guesses, as
// are all parameter lists. The class (ExternalLibraries/cri/samples/crimovie/simple_playback/CriSmpMvSoundPc.h) holds the voice, six channel
// planes the movie's callback fills, three interleaved six-channel buffers the voice plays, the
// lock, the feeder thread, the state and the samples played.
#include "CriSmpMvSoundPc.h"
#include <XAudio2.h>
#include <process.h>
#include <string.h>
#include <windows.h>

class _criheap_struct;

extern "C"
{
	LONG g_criSmpMvSoundPc_Users;                                   // 0x00E9A9AC
	IXAudio2* g_criSmpMvSoundPc_XAudio2;                            // 0x00E9A9B0
	IXAudio2MasteringVoice* g_criSmpMvSoundPc_MasteringVoice;       // 0x00E9A9B4
	_criheap_struct* g_criSmpMv_Heap;                             // 0x00E99918
	// the planes interleaved in the speaker order (front left / right, center, LFE, back left / right)
	int g_criSmpMvSoundPc_ChannelMap[6] = { 0, 1, 4, 5, 2, 3 };                      // 0x00BC35E0
	LONG g_criSmpMvSound_DeviceUsers;                               // 0x00E9A9B8
	IXAudio2* g_criSmpMvSound_DeviceXAudio2;                        // 0x00E9A9BC
	IXAudio2MasteringVoice* g_criSmpMvSound_DeviceVoice;            // 0x00E9A9C0
	XAUDIO2_VOICE_DETAILS g_criSmpMvSound_DeviceDetails;            // 0x00E9A9C4
}

unsigned int criSmpMvSoundPc_GetSamples(CriSmpMvSoundPc* self, float** planes);

// an XAudio2 object, initialised: XAudio2.h's XAudio2Create(xaudio2, 0, XAUDIO2_DEFAULT_PROCESSOR), kept out of
// line with its arguments folded in (the ids are its __uuidof copies, 0x00AB3D18 / 0x00AB3D28)
long criSmpMvSoundPc_CreateXAudio2(IXAudio2** xaudio2)
{
	IXAudio2* created;
	long result = CoCreateInstance(__uuidof(XAudio2), 0, CLSCTX_INPROC_SERVER, __uuidof(IXAudio2), reinterpret_cast<void**>(&created));
	if (result >= 0)
	{
		result = created->Initialize(0, XAUDIO2_DEFAULT_PROCESSOR);
		if (result >= 0)
		{
			*xaudio2 = created;
			return result;
		}
		created->Release();
	}
	return result;
}

CriSmpMvSoundPc::~CriSmpMvSoundPc()
{
}

// the object's defaults: no voice, nothing playing, the planes and buffers cleared
CriSmpMvSoundPc::CriSmpMvSoundPc()
	: m_voice(0), m_nextBuffer(0), m_lockMade(0), m_thread(0), m_stop(0), m_channels(0), m_paused(0), m_playing(0)
{
	memset(m_planes, 0, sizeof(m_planes));
	memset(m_buffers, 0, sizeof(m_buffers));
	memset(&m_lock, 0, sizeof(m_lock));
}

// XAudio2 and its mastering voice made for the first user
int criSmpMvSoundPc_Initialize()
{
	if (InterlockedIncrement(&g_criSmpMvSoundPc_Users) == 1)
	{
		void criSmpMvSoundPc_Finalize();
		if (FAILED(criSmpMvSoundPc_CreateXAudio2(&g_criSmpMvSoundPc_XAudio2)))
		{
			criSmpMvSoundPc_Finalize();
			return 0;
		}
		if (FAILED(g_criSmpMvSoundPc_XAudio2->CreateMasteringVoice(&g_criSmpMvSoundPc_MasteringVoice, 0, 0, 0, 0, 0)))
		{
			criSmpMvSoundPc_Finalize();
			return 0;
		}
	}
	return 1;
}

void criSmpMvSoundPc_Finalize()
{
	if (InterlockedDecrement(&g_criSmpMvSoundPc_Users) == 0)
	{
		if (g_criSmpMvSoundPc_MasteringVoice != 0)
		{
			g_criSmpMvSoundPc_MasteringVoice->DestroyVoice();
			g_criSmpMvSoundPc_MasteringVoice = 0;
		}
		if (g_criSmpMvSoundPc_XAudio2 != 0)
		{
			g_criSmpMvSoundPc_XAudio2->Release();
			g_criSmpMvSoundPc_XAudio2 = 0;
		}
	}
}

// a sound output on the movie heap, with its lock (once XAudio2 is set up)
CriSmpMvSoundPc* criSmpMvSoundPc_Create()
{
	if (g_criSmpMvSoundPc_Users == 0)
	{
		return 0;
	}
	CriSmpMvSoundPc* const sound = new (g_criSmpMv_Heap, "CriSmpMvSoundPc", 4) CriSmpMvSoundPc;
	if (sound != 0)
	{
		InitializeCriticalSection(&sound->m_lock);
		sound->m_lockMade = 1;
		return sound;
	}
	return 0;
}

// the lock deleted and the object deleted
void CriSmpMvSoundPc::Destroy()
{
	if (m_lockMade != 0)
	{
		DeleteCriticalSection(&m_lock);
		m_lockMade = 0;
	}
	delete this;
}

// one buffer of six-channel float frames: the samples from the callback (silence while not
// playing) interleaved in the speaker order and submitted to the voice
void criSmpMvSoundPc_SubmitBuffer(CriSmpMvSoundPc* self)
{
	EnterCriticalSection(&self->m_lock);
	float* planes[CriSmpMvSoundPc::kChannels];
	planes[1] = self->m_planes[1];
	planes[2] = self->m_planes[2];
	planes[3] = self->m_planes[3];
	planes[0] = self->m_planes[0];
	planes[4] = self->m_planes[4];
	planes[5] = self->m_planes[5];
	unsigned int samples;
	if (self->m_playing == 1)
	{
		samples = criSmpMvSoundPc_GetSamples(self, planes);
	}
	else
	{
		memset(planes[0], 0, sizeof(self->m_planes));
		samples = CriSmpMvSoundPc::kSamples;
	}
	float* const buffer = self->m_buffers[self->m_nextBuffer][0];
	if (samples != 0)
	{
		float* frame = buffer;
		for (unsigned int i = 0; i < samples; ++i)
		{
			for (int k = 0; k < CriSmpMvSoundPc::kChannels; ++k)
			{
				frame[k] = planes[g_criSmpMvSoundPc_ChannelMap[k]][i];
			}
			frame += CriSmpMvSoundPc::kChannels;
		}
		if (samples != 0)
		{
			XAUDIO2_BUFFER submit;
			submit.AudioBytes = samples * sizeof(self->m_buffers[0][0]);
			submit.Flags = 0;
			submit.PlayBegin = 0;
			submit.PlayLength = 0;
			submit.LoopBegin = 0;
			submit.LoopLength = 0;
			submit.LoopCount = 0;
			submit.pAudioData = reinterpret_cast<const BYTE*>(buffer);
			submit.pContext = 0;
			self->m_voice->SubmitSourceBuffer(&submit, 0);
		}
	}
	++self->m_nextBuffer;
	if (CriSmpMvSoundPc::kBuffers - 1 < self->m_nextBuffer)
	{
		self->m_nextBuffer = 0;
	}
	LeaveCriticalSection(&self->m_lock);
}

// the feeder: every 10 ms the voice kept three buffers ahead
unsigned int __stdcall criSmpMvSoundPc_Thread(void* argument)
{
	CriSmpMvSoundPc* const self = static_cast<CriSmpMvSoundPc*>(argument);
	while (self->m_stop == 0)
	{
		XAUDIO2_VOICE_STATE state;
		self->m_voice->GetState(&state);
		if (state.BuffersQueued < CriSmpMvSoundPc::kBuffers)
		{
			for (int i = CriSmpMvSoundPc::kBuffers - state.BuffersQueued; i != 0; --i)
			{
				criSmpMvSoundPc_SubmitBuffer(self);
			}
		}
		Sleep(10);
	}
	return 0;
}

// the samples from the callback: a mono movie into the center channel (the others silent), else
// all six channels; the samples played counted
unsigned int criSmpMvSoundPc_GetSamples(CriSmpMvSoundPc* self, float** planes)
{
	unsigned int samples = 0;
	const CriSmpMvSoundPc::SampleCallbackFn callback = self->m_callback;
	if (self->m_channels == 1)
	{
		if (callback != 0)
		{
			for (unsigned int i = 0; i < CriSmpMvSoundPc::kChannels; ++i)
			{
				if (i != 4)
				{
					memset(planes[i], 0, sizeof(self->m_planes[0]));
				}
			}
			const unsigned int got = self->m_callback(self->m_callbackObject, self->m_channels, planes + 4, CriSmpMvSoundPc::kSamples);
			self->m_played += got;
			return got;
		}
	}
	else if (callback != 0)
	{
		samples = callback(self->m_callbackObject, CriSmpMvSoundPc::kChannels, planes, CriSmpMvSoundPc::kSamples);
	}
	self->m_played += samples;
	return samples;
}

// a source voice (six float channels at the rate given), its feeder thread started and the
// first buffer submitted
int CriSmpMvSoundPc::Create(void*, unsigned int channels, unsigned int rate)
{
	if (channels == 0)
	{
		return 0;
	}
	m_channels = channels;
	m_rate = rate;
	WAVEFORMATEX format;
	memset(&format, 0, sizeof(format));
	format.nSamplesPerSec = rate;
	format.wFormatTag = WAVE_FORMAT_IEEE_FLOAT;
	format.nChannels = kChannels;
	format.nAvgBytesPerSec = rate * kChannels * sizeof(float);
	format.nBlockAlign = kChannels * sizeof(float);
	format.wBitsPerSample = 8 * sizeof(float);
	format.cbSize = sizeof(WAVEFORMATEX);
	if (g_criSmpMvSoundPc_XAudio2->CreateSourceVoice(&m_voice, &format, 0, 2.0f, 0, 0, 0) < 0)
	{
		Destroy();
		return 0;
	}
	const HANDLE thread = reinterpret_cast<HANDLE>(_beginthreadex(0, 0, criSmpMvSoundPc_Thread, this, CREATE_SUSPENDED, 0));
	m_thread = thread;
	if (thread == 0)
	{
		m_voice->DestroyVoice();
		Destroy();
		return 0;
	}
	SetThreadPriority(thread, THREAD_PRIORITY_HIGHEST);
	ResumeThread(m_thread);
	criSmpMvSoundPc_SubmitBuffer(this);
	m_voice->Start(0, 0);
	return 1;
}

// the feeder stopped and the voice destroyed
void CriSmpMvSoundPc::Release()
{
	if (m_thread != 0)
	{
		m_stop = 1;
		WaitForSingleObject(m_thread, INFINITE);
		CloseHandle(m_thread);
		m_thread = 0;
	}
	if (m_voice != 0)
	{
		m_voice->Stop(0, 0);
		m_voice->FlushSourceBuffers();
		m_voice->DestroyVoice();
	}
}

void CriSmpMvSoundPc::SetCallback(void* callback, void* object)
{
	m_callbackObject = object;
	m_callback = reinterpret_cast<SampleCallbackFn>(callback);
}

int CriSmpMvSoundPc::GetStatus()
{
	return m_playing;
}

// the time played in milliseconds
void CriSmpMvSoundPc::GetTime(unsigned long long* time, unsigned long long* unit)
{
	if (m_played == 0)
	{
		*time = 0;
		*unit = 1000;
		return;
	}
	*time = m_played * 1000 / m_rate;
	*unit = 1000;
}

void CriSmpMvSoundPc::Start()
{
	EnterCriticalSection(&m_lock);
	m_playing = 1;
	LeaveCriticalSection(&m_lock);
	m_played = 0;
}

void CriSmpMvSoundPc::Stop()
{
	EnterCriticalSection(&m_lock);
	m_playing = 0;
	LeaveCriticalSection(&m_lock);
	m_played = 0;
}

void CriSmpMvSoundPc::Pause(int paused)
{
	m_paused = paused;
	EnterCriticalSection(&m_lock);
	m_playing = m_paused != 1;
	LeaveCriticalSection(&m_lock);
}

void CriSmpMvSoundPc::SetVolume(float volume)
{
	if (m_playing == 1)
	{
		m_voice->SetVolume(volume, 0);
	}
}

float CriSmpMvSoundPc::GetVolume()
{
	if (m_playing == 0)
	{
		return 0.0f;
	}
	float volume;
	m_voice->GetVolume(&volume);
	return volume;
}

// the playback rate set by the frequency asked for
void CriSmpMvSoundPc::SetFrequency(unsigned int frequency)
{
	if (m_playing == 1)
	{
		m_voice->SetFrequencyRatio(static_cast<float>(static_cast<float>(frequency) / static_cast<double>(m_rate)), 0);
	}
}

unsigned int CriSmpMvSoundPc::GetFrequency()
{
	if (m_playing == 0)
	{
		return 0;
	}
	float ratio;
	m_voice->GetFrequencyRatio(&ratio);
	return static_cast<unsigned int>(static_cast<double>(m_rate) * ratio);
}

// a second XAudio2 with a 48 kHz mastering voice, kept for its details (for the first user)
int criSmpMvSound_InitializeDevice()
{
	if (InterlockedIncrement(&g_criSmpMvSound_DeviceUsers) == 1)
	{
		if (FAILED(criSmpMvSoundPc_CreateXAudio2(&g_criSmpMvSound_DeviceXAudio2)))
		{
			criSmpMvSound_FinalizeDevice();
			return 0;
		}
		if (FAILED(g_criSmpMvSound_DeviceXAudio2->CreateMasteringVoice(&g_criSmpMvSound_DeviceVoice, 0, 48000, 0, 0, 0)))
		{
			criSmpMvSound_FinalizeDevice();
			return 0;
		}
		g_criSmpMvSound_DeviceVoice->GetVoiceDetails(&g_criSmpMvSound_DeviceDetails);
	}
	return 1;
}

void criSmpMvSound_FinalizeDevice()
{
	if (InterlockedDecrement(&g_criSmpMvSound_DeviceUsers) == 0)
	{
		if (g_criSmpMvSound_DeviceVoice != 0)
		{
			g_criSmpMvSound_DeviceVoice->DestroyVoice();
			g_criSmpMvSound_DeviceVoice = 0;
		}
		if (g_criSmpMvSound_DeviceXAudio2 != 0)
		{
			g_criSmpMvSound_DeviceXAudio2->Release();
			g_criSmpMvSound_DeviceXAudio2 = 0;
		}
	}
}

// 0x0045FC10 (folded on PC with the other "return 0" functions): the output takes 32-bit float PCM
int CriSmpMvSoundPc::GetPcmFormat()
{
	return kPcmFormat_Float32;
}

// 0x0079C370 (folded on PC with the other empty functions): the 16-bit PCM source is never used
void CriSmpMvSoundPc::SetCallbackGetSint16PcmData(void*, void*)
{
}
