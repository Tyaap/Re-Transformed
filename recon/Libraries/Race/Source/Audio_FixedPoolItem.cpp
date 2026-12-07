// An audio node of the weapons' pool: the audio node, the weapon it plays for, and orphaned (its
// weapon has gone). The game audio manager is the world's.
// The PC code copies the node pointers passed by value; here they are SePtr temporaries.
#include "AudioFixedPoolItem.h"
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"
#include "SeAudio_Wwise/Common/SeAudio_Event_ParamControl.h"
#include "World.h"
#include "Libraries/Race/Source/AudioOcclusionTypes.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class WeaponObject;

void AudioFixedPoolItem::SetParent(WeaponObject* weapon)
{
	RaceHandler::m_pWorld->m_pAudioManager->AddSoundToOcclusionMgr(static_cast<SeInstanceTransformNode*>(m_pNode.Get()), weapon, OcclusionSound::kKind_Weapon);
	m_pWeapon = weapon;
	m_orphaned = 0;
}

void AudioFixedPoolItem::SetOrphaned()
{
	RaceHandler::m_pWorld->m_pAudioManager->RemoveSoundFromOcclusionMgr(static_cast<SeInstanceTransformNode*>(m_pNode.Get()), m_pWeapon, 0);
	m_pWeapon = 0;
	m_orphaned = 1;
}

AudioFixedPoolItem::AudioFixedPoolItem()
{
}

// taken from the pool: silent, heard in the environment and by the doppler
void AudioFixedPoolItem::OnCreate()
{
	m_pNode.Get()->StopAll();
	SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->AddEnvironmentSubscriber(static_cast<SeInstanceTransformNode*>(m_pNode.Get()));
	RaceHandler::m_pWorld->m_pAudioManager->AddSoundToDoppler(SePtr<SeInstanceTransformNode>(static_cast<SeInstanceTransformNode*>(m_pNode.Get())));
	m_pWeapon = 0;
	m_orphaned = 1;
}

void AudioFixedPoolItem::OnDestroy(unsigned int)
{
	RaceHandler::m_pWorld->m_pAudioManager->RemoveSoundFromDoppler(SePtr<SeInstanceTransformNode>(static_cast<SeInstanceTransformNode*>(m_pNode.Get())));
	SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->RemoveEnvironmentSubscriber(static_cast<SeInstanceTransformNode*>(m_pNode.Get()));
	RaceHandler::m_pWorld->m_pAudioManager->RemoveSoundFromDistanceMixer(static_cast<SeInstanceTransformNode*>(m_pNode.Get()));
}

// the node is silenced and released
AudioFixedPoolItem::~AudioFixedPoolItem()
{
	m_pNode.Get()->StopAll();
	m_pNode = static_cast<SeAudio_Wwise_ParamControl_InstanceNode*>(0);
}
