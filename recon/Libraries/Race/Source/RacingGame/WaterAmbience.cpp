// A water ambience sound (0x140, aligned 16): its owner (whose parameter control definition makes the sound), a frame, bounds,
// the attenuation scale, the sound's instance and the water surface it samples. Created once: the instance is named
// "SeAudio_Water_Amb_Instance<n>" (n counting up from the global), found by that name or else instanced from the definition,
// updated and given the attenuation scale on its Wwise game object.
// The manager (0x98) owns four ambiences, the water simulations of the scene's Water13 definitions (up to 16) and the parameter
// control definition. Its reset resets every ambience.
#include "SeCore/Common/SeApp.h"
#include "SeAudio_Wwise/Common/SeAudio_Event_ParamControl.h"

#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "Libraries/Water/Common/Water13Node.h"
#include "WaterAmbience.h"

#include "Libraries/Water/Common/WaterManager.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <stdio.h>

#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "SlCore/Common/SlStringT.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
static int WaterAmbId;                                           // 0x00C4E744
SlStringT<char> g_WaterSimName("WaterSim_");                                     // 0x00C4E788  only constructed and destroyed

// inline: bounds open (1e7 / -1e7), no instance, a still surface; the owner set last
inline WaterAmbience::WaterAmbience(::WaterAmbienceManager* owner)
	: m_properties(0)
{
	SlSimdMath::SlVec(1.0e7f, 1.0e7f, 1.0e7f, 1.0e7f).Store(&m_boundsMin.X());
	SlSimdMath::SlVec(-1.0e7f, -1.0e7f, -1.0e7f, -1.0e7f).Store(&m_boundsMax.X());
	m_pOwner = owner;
}

// inline: everything cleared, the frame the identity, the attenuation 60; the sounds stopped
inline void WaterAmbience::Reset()
{
	m_unknown4[0] = 0.0f;
	m_unknown4[1] = 0.0f;
	m_unknown4[2] = 0.0f;
	SlSimdMath::SlMat::Identity().Store(m_frame);
	const SlSimdMath::SlVec zero(0.0f, 0.0f, 0.0f, 0.0f);
	zero.Store(&m_boundsMin.X());
	zero.Store(&m_boundsMax.X());
	m_attenuation = 60.0f;
	m_unknown130 = 0;
	m_unknown134 = 0;
	m_unknown138 = 0;
	if (m_pInstance.Get() != 0)
	{
		m_pInstance->StopAll();
	}
	m_unknown138 = 0;
}

// inline: the instance dropped first, then the reset
inline WaterAmbience::~WaterAmbience()
{
	m_pInstance.Release();
	Reset();
}

// Reset: each of the four ambiences is reset.
void WaterAmbienceManager::Reset()
{
	for (int i = 0; i < 4; ++i)
	{
		m_ambiences[i]->Reset();
	}
}

// empty on the PC (the linker folded it into the shared empty function 0x0075B850)
void WaterAmbienceManager::Update()
{
}

void WaterAmbience::OnCreate()
{
	::WaterAmbienceManager* const owner = m_pOwner;
	if (owner == 0 || owner->m_pDefinition.Get() == 0 || m_pInstance.Get() != 0)
	{
		return;
	}
	char name[0x80];
	sprintf_s(name, sizeof(name), "SeAudio_Water_Amb_Instance%i", WaterAmbId++);
	m_pInstance = SePtr<SeAudio_Wwise_ParamControl_InstanceNode>(static_cast<SeAudio_Wwise_ParamControl_InstanceNode*>(SeApp::ms_pSingleton->FindNodeByName(name, 1, 1).Get()));
	if (m_pInstance.Get() == 0)
	{
		m_pInstance = SePtr<SeAudio_Wwise_ParamControl_InstanceNode>(static_cast<SeAudio_Wwise_ParamControl_InstanceNode*>(owner->m_pDefinition->Instance(name, 0, 1).Get()));
	}
	static_cast<SeNodeBase*>(m_pInstance.Get())->OnUpdate();
	SlAudio_Wwise::SetGameObjAttenuationScale(m_pInstance->m_gameObject, m_attenuation);
}

// Construction: no definition, four ambiences, no simulations, everything reset.
WaterAmbienceManager::WaterAmbienceManager()
{
	for (int i = 0; i < 4; ++i)
	{
		m_ambiences[i] = new (0x10)::WaterAmbience(this);
	}
	for (int i = 0; i < 16; ++i)
	{
		m_pSimulations[i] = 0;
	}
	Reset();
}

// Destruction: reset, no simulations, the definition dropped, the four ambiences deleted.
WaterAmbienceManager::~WaterAmbienceManager()
{
	Reset();
	for (int i = 0; i < 16; ++i)
	{
		m_pSimulations[i] = 0;
	}
	m_pDefinition = 0;
	for (int i = 0; i < 4; ++i)
	{
		delete m_ambiences[i];
	}
}

// SetUpFromScene: the instance count restarts; the water manager's definitions that
// are Water13DefNodes give their simulations to the list (up to 16), both of the water manager's
// trees held while it looks. Without one yet the manager makes its parameter control definition
// (flagged 0x20000). Each of the four ambiences is then created.
void WaterAmbienceManager::SetUpFromScene()
{
	WaterManager* const water = WaterManager::ms_pSE_RTTI_SINGLETON;
	unsigned int found = 0;
	WaterAmbId = 0;
	water->m_instanceLock.Lock();
	++water->m_instanceWalks;
	water->m_definitionLock.Lock();
	++water->m_definitionWalks;
	::Water13Simulation** slot = m_pSimulations;
	for (SeManagedNodeMap::const_iterator node = water->m_pDefinitions->begin(); node != water->m_pDefinitions->end(); ++node)
	{
		SeNodeBase* const definition = node->second;
		if (definition->IsA(Water13DefNode::m_SE_RTTI) && found < 0x10)
		{
			*slot = static_cast<Water13DefNode*>(definition)->m_simulation.Get();
			++found;
			++slot;
		}
	}
	--water->m_definitionWalks;
	water->m_definitionLock.Unlock();
	--water->m_instanceWalks;
	water->m_instanceLock.Unlock();
	if (m_pDefinition.Get() == 0)
	{
		m_pDefinition = SeCreateNode< ::SeAudio_Wwise_ParamControl_DefinitionNode>();
		SeNodeBase* const control = m_pDefinition.Get();
		control->ModifyNodeBaseFlags(SeNodeBaseFlag_DontSave, 0);
	}
	for (int i = 0; i < 4; ++i)
	{
		::WaterAmbience* const ambience = m_ambiences[i];
		if (ambience != 0)
		{
			ambience->OnCreate();
		}
	}
}
