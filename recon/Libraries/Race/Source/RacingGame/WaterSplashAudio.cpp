#include "SeCore/Common/SeNodeBase.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "Libraries/Race/Source/RacingGame/WaterSplashAudio.h"

#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include <float.h>
#include <math.h>
#include <new>
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SlCore/Common/SlStringT.h"
#include "SeAudio_Wwise/Common/SeAudio_Wwise_Event_Node.h"

#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "Libraries/Water/Common/Water13Simulation.h"
#include "Libraries/Water/Common/Water13CircularSplash.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

int g_WaveAudio_NextId;                                              // 0x00BCF8B4

namespace
{
	const int kWaveCount = 16;
}

int WaveAudio::GetCircularWaveDimensions()
{
	using namespace SlSimdMath;
	const SlVector4& age = static_cast<const Water13CircularSplash::Splash*>(m_pSplash)->m_range;
	if (!AllLess(SlVec::Zero(), SlVec(age)) || !(m_definition.m_range > 0.0f))
	{
		return 0;
	}
	float radius = m_definition.m_range - age.X();
	radius = radius * m_definition.m_width + m_definition.m_phase;
	m_radius = radius / m_definition.m_speed;
	float rise = age.X() / m_definition.m_range;
	rise = rise * m_definition.m_amplitude;
	const SlVec origin = SlVec::Splat(rise) * SlVec(m_pSimulation->m_matrix.row[1]) + SlVec(m_position);
	SlVec(1.0f, 0.0f, 0.0f, 0.0f).Store(m_frame.row[0]);
	SlVec(0.0f, 1.0f, 0.0f, 0.0f).Store(m_frame.row[1]);
	SlVec(0.0f, 0.0f, 1.0f, 0.0f).Store(m_frame.row[2]);
	SlVec(0.0f, 0.0f, 0.0f, 1.0f).Store(m_frame.row[3]);
	SlVec(m_pSimulation->m_matrix.row[0]).Store(m_frame.row[0]);
	SlVec(m_pSimulation->m_matrix.row[1]).Store(m_frame.row[1]);
	SlVec(m_pSimulation->m_matrix.row[2]).Store(m_frame.row[2]);
	origin.Store(m_frame.row[3]);
	return 1;
}

int WaveAudio::GetClosestListenerPosition(const SlSimdMath::SlVector4& point, SlSimdMath::SlVector4& closest)
{
	if (SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON == 0)
	{
		return 0;
	}
	const Se_TPointerArray<SeInstanceNode >* const instances = SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->m_pListenerDefinition->GetInstances();
	const SeInstanceTransformNode* best = 0;
	float bestDistance = FLT_MAX;
	for (unsigned int i = 0; i < instances->GetSize(); ++i)
	{
		// the listeners are transform instances; their position is the world matrix's last row
		const SeInstanceTransformNode* const listener = static_cast<const SeInstanceTransformNode*>(instances->Get(i));
		if (listener == 0)
		{
			continue;
		}
		const float distance = SlSimdMath::LengthSq3(SlSimdMath::SlVec(listener->m_world.row[3]) - SlSimdMath::SlVec(point)).X();
		if (distance < bestDistance)
		{
			bestDistance = distance;
			best = listener;
		}
	}
	if (best == 0)
	{
		return 0;
	}
	closest = best->m_world.row[3];
	return 1;
}

void WaveAudio::SetActive()
{
	for (int i = 0; i < 2; ++i)
	{
		SeAudio_Wwise_Event_InstanceNode* const event = m_events[i].Get();
		event->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
	}
	m_active = 1;
}

// Deactivating hides both events (node flags 1 and 8 cleared), stops them, resets the volume and
// the wave's state, position and frame (identity).
void WaveAudio::Deactivate()
{
	for (int i = 0; i < 2; ++i)
	{
		m_volume->m_attenuationScale = 1.0f;
		SeAudio_Wwise_Event_InstanceNode* const event = m_events[i].Get();
		event->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
		event->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRenderDebug);
		SlAudio_Wwise::StopAll(event->m_gameObject);
	}
	m_active = 0;
	m_pSplash = 0;
	m_state = -1;
	m_position = g_SlVector4_Zero;
	SlSimdMath::SlMat::Identity().Store(m_frame);
}

void WaveAudio::UpdateNodePosition()
{
	using namespace SlSimdMath;
	const int state = m_state;
	if (state == -1)
	{
		if (m_active == 1)
		{
			Deactivate();
		}
		return;
	}
	if (state != 1)
	{
		return;
	}
	SlVector4 listener;
	if (GetCircularWaveDimensions() && GetClosestListenerPosition(m_frame.row[3], listener))
	{
		const SlVec centre(m_frame.row[3]);
		const SlVec axis(m_frame.row[1]);
		const SlVec direction = Normalise3(SlVec(listener) - centre);
		const float slope = static_cast<float>(tan(Dot3(direction, axis).X()));
		const float radius = m_radius;
		const float drop = slope * radius;
		if (m_events[0].Get() != 0)
		{
			SeAudio_Wwise_Event_InstanceNode* const node = m_events[0].Get();
			const SlVec position = SlVec::Splat(radius) * direction + centre - Normalise3(axis) * SlVec::Splat(drop);
			node->SignalDirty();
			position.Store(node->m_world.row[3]);
			node->UpdatePosition(1);
		}
		if (m_events[1].Get() != 0)
		{
			SeAudio_Wwise_Event_InstanceNode* const node = m_events[1].Get();
			const SlVec position = SlVec(m_position);
			node->SignalDirty();
			position.Store(node->m_world.row[3]);
			node->UpdatePosition(1);
		}
		return;
	}
	if (m_events[1].Get() != 0 && m_events[1]->IsPlaying())
	{
		return;
	}
	m_state = -1;
}

// Each active wave follows its splash, and a falling wave's volume RTPC follows its splash's age
// over its length.
void WaterSplashAudioManager::Update(float)
{
	for (unsigned int i = 0; i < m_waves.GetSize(); ++i)
	{
		WaveAudio* const wave = m_waves.Get(i);
		if (wave->m_active == 0)
		{
			continue;
		}
		wave->UpdateNodePosition();
		const int state = wave->m_state;
		const WaveSoundParams& params = wave->m_pManager->m_params[state];
		if (state == 1 && wave->m_definition.m_range > 0.0f)
		{
			const float ratio = static_cast<const Water13CircularSplash::Splash*>(wave->m_pSplash)->m_range.X() / wave->m_definition.m_range;
			SlAudio_Wwise::SetRTPCValue(params.m_rtpcVolume, ratio * params.m_rtpcScale,
				wave->m_events[0]->m_gameObject);
		}
	}
}

void WaterSplashAudioManager::RemoveSplash(Water13Splash* splash)
{
	const unsigned int count = m_waves.GetSize();
	for (unsigned int i = 0; i < count; ++i)
	{
		WaveAudio* const wave = m_waves.Get(i);
		if (wave->m_pSplash == splash)
		{
			wave->Deactivate();
			return;
		}
	}
}

WaveAudio::WaveAudio(WaterSplashAudioManager* manager)
{
	for (int i = 0; i < 10; ++i)
	{
		m_unknownC[i] = 0.0f;
	}
	m_volume = SeCreateNode<SeAudio_Wwise_Event_DefinitionNode>();
	m_volume->ModifyNodeBaseFlags(SeNodeBaseFlag_DontSave, 0);
	m_volume->m_environmental = 1;
	m_volume->m_simultaneousPlay = 1;
	SlStringT<char> name;
	name.Sprintf("WaterSplash_Audio_%i_", g_WaveAudio_NextId++);
	m_volume->SetUidName(name.AsChar(), 1);
	for (int i = 0; i < 2; ++i)
	{
		m_events[i] = SePtr<SeAudio_Wwise_Event_InstanceNode >(static_cast<SeAudio_Wwise_Event_InstanceNode*>(m_volume->Instance(0, 0, 1).Get()));
		m_events[i]->OnUpdate();
	}
	m_pManager = manager;
	Deactivate();
}

WaveAudio::~WaveAudio()
{
	m_volume = static_cast<SeAudio_Wwise_Event_DefinitionNode*>(0);
	for (int i = 0; i < 2; ++i)
	{
		m_events[i] = static_cast<SeAudio_Wwise_Event_InstanceNode*>(0);
	}
}

void WaterSplashAudioManager::AddSplash(Water13Splash* splash, ::Water13Simulation* simulation, const void* definition,
	const SlSimdMath::SlVector4& position)
{
	const unsigned int count = m_waves.GetSize();
	for (unsigned int i = 0; i < count; ++i)
	{
		WaveAudio* const wave = m_waves[i];
		if (wave->m_active != 0)
		{
			continue;
		}
		wave->m_pSplash = splash;
		wave->m_pSimulation = simulation;
		wave->m_state = 1;
		wave->m_definition = *static_cast<const Water13CircularSplash::Definition*>(definition);
		SeAudio_Wwise_Event_InstanceNode* const first = wave->m_events[0].Get();
		SeAudio_Wwise_Event_InstanceNode* const second = wave->m_events[1].Get();
		first->m_attenuationOverride = wave->m_definition.m_amplitude * 10.0f;
		wave->m_position = position;
		const WaveSoundParams& params = wave->m_pManager->m_params[wave->m_state];
		const float scale = params.m_rtpcScale * 0.5f;
		const unsigned int object = first->m_gameObject;
		SlAudio_Wwise::SetRTPCValue(params.m_rtpcUnset, scale, object);
		SlAudio_Wwise::SetRTPCValue(params.m_rtpcHeight, scale, object);
		SlAudio_Wwise::SetRTPCValue(params.m_rtpcVolume, scale, object);
		first->PostEvent(params.m_playWave, 1);
		second->PostEvent(params.m_playSplash, 1);
		wave->SetActive();
		return;
	}
}

WaterSplashAudioManager::WaterSplashAudioManager()
{
	for (int i = 0; i < kWaveCount; ++i)
	{
		WaveAudio* const wave = new (0x10) WaveAudio(this);
		m_waves.Add(wave);
		for (int k = 0; k < 2; ++k)
		{
			SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->AddToWorld(SePtr<SeGraphNode>(wave->m_events[k].Get()));
		}
	}
}

// Every wave's events leave the Wwise manager; the waves go with their array.
WaterSplashAudioManager::~WaterSplashAudioManager()
{
	for (int i = 0; i < kWaveCount; ++i)
	{
		for (int k = 0; k < 2; ++k)
		{
			SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->RemoveSoundNode(m_waves[i]->m_events[k]);
		}
	}
	m_waves.DeleteAll();
}
