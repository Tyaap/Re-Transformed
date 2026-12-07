#include "Libraries/Race/Source/Audio_Occlusion.h"

#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "World.h"
#include <new>
#include "SlMemory/Common/SlMemory.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/RacingGame/WeaponObject.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/EControlTypes.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"
#include "SeAudio_Wwise/Common/SeAudio_Wwise_Listener_Node.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

float g_AudioOcclusion_ObstructionScale = 0.4f;                             // 0x00B978BC

void AudioOcclusionManager::Reset()
{
	if (m_sounds.GetSize() == 0)
	{
		return;
	}
	for (unsigned int i = m_sounds.GetSize() - 1; i != 0; --i)
	{
		if (m_sounds[i].m_kind == OcclusionSound::kKind_Weapon)
		{
			GameAudioManager::SetObstructionOcclusionValues(m_sounds[i].m_node, 0.0f);
			m_sounds.RemoveAtSwap(i);
		}
	}
}

void AudioOcclusionManager::RemoveSound(SeInstanceTransformNode* node, void*, int)
{
	GameAudioManager::SetObstructionOcclusionValues(node, 0.0f);
	const unsigned int count = m_sounds.GetSize();
	unsigned int i = 0;
	while (i < count && m_sounds[i].m_node != node)
	{
		++i;
	}
	if (i != count)
	{
		m_sounds.RemoveAtSwap(i);
	}
}

// A sound's occlusion for this frame: the owner is a weapon (kind 0) or a racer (kinds 1 and 2). The
// distance is to the first listener. Close sounds are not occluded, sounds in the listener's view
// a little, others more; the current value moves towards the obstruction by a fixed step and goes
// to the audio manager.

void OcclusionSound::Update()
{
	using namespace SlSimdMath;
	int outOfRace = 0;
	int close = 0;
	switch (m_kind)
	{
	case kKind_Weapon:
		close = static_cast<WeaponObject*>(m_owner)->IsPlayerCentric();
		break;
	case kKind_Racer:
		if (!(static_cast<Racer*>(m_owner)->m_control == EControlType_AI || static_cast<Racer*>(m_owner)->m_control == EControlType_RemoteAI || static_cast<Racer*>(m_owner)->m_control == EControlType_Remote))
		{
			close = 1;
		}
		else
		{
			close = 0;
			outOfRace = 1;
		}
		break;
	case kKind_RacerOther:
		if (!(static_cast<Racer*>(m_owner)->m_control == EControlType_AI || static_cast<Racer*>(m_owner)->m_control == EControlType_RemoteAI || static_cast<Racer*>(m_owner)->m_control == EControlType_Remote))
		{
			close = 1;
		}
		else
		{
			close = 0;
		}
		break;
	}
	const int inView = RaceHandler::m_pWorld->m_pAudioManager->IsInListenerView(m_node->m_world.row[3]);
	m_distance = 0.0f;
	SeAudio_WwiseManager* const audio = SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON;
	if (audio->m_pListenerDefinition.Get() != 0 && audio->m_pListenerDefinition.Get()->GetInstances()->GetSize() != 0 &&
		audio->m_pListenerDefinition.Get()->GetInstance(0).Get() != 0)
	{
		SeAudio_Wwise_Listener_InstanceNode* const listener =
			static_cast<SeAudio_Wwise_Listener_InstanceNode*>(audio->m_pListenerDefinition.Get()->GetInstance(0).Get());
		const SlVec to = SlVec(m_node->m_world.row[3]) - SlVec(*listener->GetPosition());
		m_distance = LengthSq3(to).X();
	}
	switch (m_kind)
	{
	case kKind_Weapon:
	{
		const WeaponObject* const weapon = static_cast<const WeaponObject*>(m_owner);
		if (weapon != 0 && weapon->m_type == ::kWPN_BOOST && (weapon->m_pOwnerRacer->m_control == EControlType_AI || weapon->m_pOwnerRacer->m_control == EControlType_RemoteAI || weapon->m_pOwnerRacer->m_control == EControlType_Remote))
		{
			m_wanted = 3.0f;
			goto adjust;
		}
		break;
	}
	case kKind_Racer:
		if (outOfRace != 0)
		{
			m_wanted = 0.25f;
		}
		break;
	}
	if (outOfRace == 0)
	{
		if (close != 0)
		{
			m_wanted = 0.0f;
		}
		else if (inView != 0)
		{
			m_wanted = 1.65f;
		}
		else
		{
			m_wanted = 3.0f;
		}
	}
adjust:
	if (m_current == m_obstruction)
	{
		return;
	}
	const double kStep = 0.01f;  // widened float literal (fadd / fsub qword)
	if (m_current < m_obstruction)
	{
		m_current = static_cast<float>(m_current + kStep);
	}
	else if (m_current > m_obstruction)
	{
		m_current = static_cast<float>(m_current - kStep);
	}
	const float value = m_current < 0.0f ? 0.0f : (m_current > m_obstruction ? m_obstruction : m_current);
	m_current = value;
	GameAudioManager::SetObstructionOcclusionValues(m_node, value);
}

AudioOcclusionManager::AudioOcclusionManager()
{
	Reset();
}

AudioOcclusionManager::~AudioOcclusionManager()
{
	m_sounds.DestroyAll();
}

// AddSound: a sound joins the occlusion list: the node, the sound and its flags, no occlusion yet
// (wanted FLT_MAX).

void AudioOcclusionManager::AddSound(SeInstanceTransformNode* node, void* sound, int flags)
{
	m_sounds.Add(OcclusionSound(sound, node, flags));
}

void AudioOcclusionManager::Update(float)
{
	for (unsigned int i = 0; i < m_sounds.GetSize(); ++i)
	{
		m_sounds[i].Update();
	}
	if (RaceHandler::m_pWorld->m_pAudioManager->m_occlusionOn == 0)
	{
		for (unsigned int i = 0; i < m_sounds.GetSize(); ++i)
		{
			m_sounds[i].m_obstruction = 0.0f;
		}
		return;
	}
	for (unsigned int i = 0; i < m_sounds.GetSize(); ++i)
	{
		m_sounds[i].m_obstruction = m_sounds[i].m_wanted * g_AudioOcclusion_ObstructionScale;
	}
}
