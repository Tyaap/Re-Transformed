#include "DopplerCalcuator.h"
#include "Libraries/Race/Source/Audio_Doppler.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"
#include "SeAudio_Wwise/Common/SeAudio_Wwise_Listener_Node.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include <math.h>
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

unsigned int g_AudioDistanceMixing_Rtpc = SlAudio_Wwise::GetIDFromString("Doppler");                             // 0x00C4E7E8  DopplerCalcuator::m_uDopplerRTCP
float g_Doppler_MinFactor = 0.05f;                                           // 0x00B977FC  0.05: smaller factors are taken as 0

namespace
{
	const int kMaxCars = 10;
	const float kMaxDoppler = 2.0f;
	const float kRtpcUnchanged = 50.0f;
	const float kRtpcTolerance = 0.02f;
}

// (no address of its own: inlined everywhere)
inline void DopplerSound::Reset()
{
	m_node = 0;
	m_current = 1.0f;
	m_prevDistanceSq = 0.0f;
	m_distanceSq = 0.0f;
	m_lastRtpc = 0.0f;
	m_target = 1.0f;
}

DopplerSound::DopplerSound(const DopplerSound& other)
{
	Reset();
	m_node = other.m_node;
	m_current = other.m_current;
	m_target = other.m_target;
	m_prevDistanceSq = other.m_prevDistanceSq;
	m_distanceSq = other.m_distanceSq;
	m_lastRtpc = other.m_lastRtpc;
}

DopplerSound::DopplerSound(SePtr<SeNodeBase > node)
{
	Reset();
	m_node = SePtr<SeNodeBase >(node);
	m_current = 1.0f;
	m_target = 1.0f;
	m_lastRtpc = 0.0f;
}

void DopplerCalcuator::SetSmoothing(float smoothing)
{
	m_smoothing = smoothing;
}

void DopplerCalcuator::SetFrameSkip(int frames)
{
	m_frameSkip = frames;
	m_frameCounter = frames;
}

void DopplerCalcuator::GetListenerPos(SlSimdMath::SlVector4* position)
{
	SeAudio_Wwise_Listener_InstanceNode* const listener = m_listener.Get();
	if (RaceHandler::m_eRaceSituation == ::eRaceSituation_Racing && listener != 0)
	{
		const unsigned int index = listener->GetListenerIndex();
		for (int car = 0; car < kMaxCars; ++car)
		{
			if (RaceHandler::m_ppCar == 0 || car < 0 || car >= RaceHandler::m_iNumCarsInRace)
			{
				continue;
			}
			Racer* const racer = RaceHandler::m_ppCar[car];
			if (racer != 0 && index == racer->m_view)
			{
				*position = racer->GetPhysPosition();
				return;
			}
		}
	}
	if (m_listener.Get() != 0)
	{
		*position = *m_listener.Get()->GetPosition();
		return;
	}
	SlSimdMath::SlVec(g_SlVector4_Zero).Store(*position);
}

void DopplerCalcuator::Refresh()
{
	for (unsigned int i = 0; i < m_sounds.GetSize(); ++i)
	{
		SlAudio_Wwise::ResetRTPCValue(g_AudioDistanceMixing_Rtpc, SeAudio_WwiseManager::GetObjectId(m_sounds[i].m_node.Get()));
	}
}

unsigned int DopplerCalcuator::GetActive() const
{
	return m_active;
}

void DopplerCalcuator::SetSpeedOfSound(float speed)
{
	m_speedOfSound = speed;
}

void DopplerCalcuator::CalcDoppler()
{
	if (m_listener.Get() == 0 || m_active == 0)
	{
		return;
	}
	const float frameTime = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
	const SlSimdMath::SlVec listener(*static_cast<const SlSimdMath::SlVector4*>(m_listener->GetPosition()));
	for (unsigned int i = 0; i < m_sounds.GetSize(); ++i)
	{
		DopplerSound& sound = m_sounds[i];
		sound.m_prevDistanceSq = sound.m_distanceSq;
		sound.m_distanceSq = SlSimdMath::LengthSq3(SlSimdMath::SlVec(static_cast<SeInstanceTransformNode*>(sound.m_node.Get())->m_world.row[3]) - listener).X();
		const float speed = m_speedOfSound;
		float doppler = (speed - (static_cast<float>(sqrt(sound.m_distanceSq)) - static_cast<float>(sqrt(sound.m_prevDistanceSq))) / frameTime) / m_speedOfSound;
		if (!(doppler < 0.0f))
		{
			if (doppler > kMaxDoppler)
			{
				doppler = kMaxDoppler;
			}
		}
		else
		{
			doppler = 0.0f;
		}
		sound.m_target = doppler;
		if (!(doppler > 0.0f))
		{
			doppler = -doppler;
		}
		if (doppler < g_Doppler_MinFactor)
		{
			sound.m_target = 0.0f;
		}
	}
}

// on or off, with every sound's RTPC reset
void DopplerCalcuator::SetActive(int active)
{
	m_active = active;
	Refresh();
}

void DopplerCalcuator::Update()
{
	if (--m_frameCounter < 0)
	{
		CalcDoppler();
	}
	for (unsigned int i = 0; i < m_sounds.GetSize(); ++i)
	{
		DopplerSound& sound = m_sounds[i];
		if (sound.m_target == sound.m_current)
		{
			continue;
		}
		const float difference = sound.m_current - sound.m_target;
		const float change = difference > 0.0f ? difference : -difference;
		if (change >= m_fastChangeThreshold)
		{
			if (sound.m_current != sound.m_target)     // one step towards the target: the rising rate when it goes up
			{
				const float rate = sound.m_target - sound.m_current > 0.0f ? m_fastRiseRate : m_fastFallRate;
				sound.m_current = sound.m_current + rate * (sound.m_target - sound.m_current);
			}
		}
		else
		{
			if (sound.m_current != sound.m_target)     // one step towards the target: the rising rate when it goes up
			{
				const float rate = sound.m_target - sound.m_current > 0.0f ? m_riseRate : m_fallRate;
				sound.m_current = sound.m_current + rate * (sound.m_target - sound.m_current);
			}
		}
		const unsigned int object = SeAudio_WwiseManager::GetObjectId(sound.m_node.Get());
		const float rtpc = static_cast<float>(static_cast<int>(sound.m_current * 0.5f * 100.0f));
		const float fromUnchanged = rtpc - kRtpcUnchanged;
		const float offset = fromUnchanged > 0.0f ? fromUnchanged : -fromUnchanged;
		if (object != 0 && offset > kRtpcTolerance && rtpc != sound.m_lastRtpc)
		{
			SlAudio_Wwise::SetRTPCValue(g_AudioDistanceMixing_Rtpc, rtpc, object);
			sound.m_lastRtpc = rtpc;
		}
	}
	if (m_frameCounter < 0)
	{
		m_frameCounter = m_frameSkip;
	}
}

DopplerSound::~DopplerSound()
{
	Reset();
}

void DopplerCalcuator::SetListener(SePtr<SeAudio_Wwise_Listener_InstanceNode > listener)
{
	m_listener = listener;
}

// the sound of that node taken out (the last sound moves into its place)
void DopplerCalcuator::Remove(SePtr<SeNodeBase > node)
{
	const DopplerSound removed(node);
	const DopplerSound key(node);
	unsigned int index = 0;
	while (index < m_sounds.GetSize() && m_sounds[index].m_node.Get() != key.m_node.Get())
	{
		++index;
	}
	if (index != m_sounds.GetSize())
	{
		m_sounds.RemoveAtSwap(index);
	}
}

// every sound's RTPC reset and the sounds dropped
void DopplerCalcuator::RemoveAll()
{
	for (unsigned int i = 0; i < m_sounds.GetSize(); ++i)
	{
		SlAudio_Wwise::ResetRTPCValue(g_AudioDistanceMixing_Rtpc, SeAudio_WwiseManager::GetObjectId(m_sounds[i].m_node.Get()));
	}
	m_sounds.DestroyAll();
}

// a node's sound added (once): its RTPC reset and its distance from the listener measured
void DopplerCalcuator::Add(SePtr<SeNodeBase > node)
{
	DopplerSound sound(node);
	unsigned int found = 0xFFFFFFFF;
	for (unsigned int i = 0; i < m_sounds.GetSize(); ++i)
	{
		if (sound.m_node.Get() == m_sounds[i].m_node.Get())
		{
			found = i;
			break;
		}
	}
	if (found != 0xFFFFFFFF)
	{
		return;
	}
	SlSimdMath::SlVector4 listener;
	GetListenerPos(&listener);
	SlAudio_Wwise::ResetRTPCValue(g_AudioDistanceMixing_Rtpc, SeAudio_WwiseManager::GetObjectId(sound.m_node.Get()));
	sound.m_prevDistanceSq = sound.m_distanceSq;
	sound.m_distanceSq = SlSimdMath::LengthSq3(SlSimdMath::SlVec(static_cast<SeInstanceTransformNode*>(sound.m_node.Get())->m_world.row[3]) - SlSimdMath::SlVec(listener)).X();
	m_sounds.Add(sound);
}

DopplerCalcuator::DopplerCalcuator()
	: m_speedOfSound(343.0f), m_smoothing(0.0333f), m_riseRate(0.04f), m_fallRate(0.04f), m_fastChangeThreshold(0.75f),
	m_fastRiseRate(0.2f), m_fastFallRate(0.2f)
{
	m_listener = 0;
	m_active = 0;
	SlSimdMath::SlVec(g_SlVector4_Zero).Store(m_unknown30);
	m_frameSkip = 0;
	m_frameCounter = 0;
	RemoveAll();
}

DopplerCalcuator::~DopplerCalcuator()
{
	RemoveAll();
}
