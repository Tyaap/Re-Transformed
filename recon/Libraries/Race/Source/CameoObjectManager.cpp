#include "Libraries/Race/Source/RacingGame/CameoBehaviourFlagman.h"
#include "Libraries/Race/Source/RacingGame/CameoObject.h"
#include "CameoObjectManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeCore/Common/SeApp.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeManagerBase.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class Racer;
class SeMenu;

CameoObjectManager* CameoObjectManager::ms_pSE_RTTI_SINGLETON;    // 0x00E9A3EC

// 0x0050CA90: forwards to SeNodeBase::OnDelete (0x00500A60)
void CameoObjectManager::OnDelete()
{
	this->::SeNodeBase::OnDelete();
}

// 0x0066F540: forwards to SeManagerBase::OnReset (0x0050AA90)
int CameoObjectManager::OnReset()
{
	return this->::SeManagerBase::OnReset();
}

// 0x0066F550: forwards to SeManagerBase::OnDump (0x0050AEA0)
int CameoObjectManager::OnDump()
{
	return this->::SeManagerBase::OnDump();
}

// The cameo object manager is named "CameoObjectManager" and starts with no objects.
CameoObjectManager::CameoObjectManager()
{
	SetUidName("CameoObjectManager", 1);
	m_enabled = 0;
	m_pFlagMan = 0;
}

SE_RTTI* CameoObjectManager::GetSE_RTTI() const
{
	return &CameoObjectManager::m_SE_RTTI;
}

SE_RTTI* CameoObjectManager::GetSE_RTTIPtr() const
{
	return &CameoObjectManager::m_SE_RTTI;
}

int CameoObjectManager::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int CameoObjectManager::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void CameoObjectManager::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

void CameoObjectManager::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszIcon = "Icons/EmActorNode.bmp";
	m_SE_RTTI.m_pszOpenIcon = "Icons/EmActorNode.bmp";
	m_SE_RTTI.m_pszCategory = "CameoObject";
}

void CameoObjectManager::Close()
{
	m_pFlagMan = 0;
}

void CameoObjectManager::MoveFlagManToLine(float time)
{
	if (m_pFlagMan != 0)
	{
		CameoBehaviourFlagman* const flagMan = static_cast<CameoBehaviourFlagman*>(m_pFlagMan->GetBehaviour());
		if (flagMan != 0)
		{
			flagMan->SetMoveToStartLine(time);
		}
	}
}

void CameoObjectManager::WaveFlagMan()
{
	if (m_pFlagMan != 0)
	{
		CameoBehaviourFlagman* const flagMan = static_cast<CameoBehaviourFlagman*>(m_pFlagMan->GetBehaviour());
		if (flagMan != 0)
		{
			flagMan->SetWaveFlag();
		}
	}
}

void CameoObjectManager::OnRacerFinalLap(Racer* racer)
{
	if (m_pFlagMan != 0)
	{
		CameoBehaviourFlagman* const flagMan = static_cast<CameoBehaviourFlagman*>(m_pFlagMan->GetBehaviour());
		if (flagMan != 0)
		{
			flagMan->PlayFinalLapAnimation(racer);
		}
	}
}

// 0x0044A790 folded on PC with RaceNodeManager::OnPostUpdate
void CameoObjectManager::OnPostUpdate()
{
	m_instanceLock.Lock();
	++m_instanceWalks;
	SeManagedNodeMap::const_iterator node = m_pInstances->begin();
	while (node != m_pInstances->end())
	{
		SeNodeBase* const instance = node->second;
		if ((instance->m_nodeFlags & SeNodeBaseFlag_ReadyForDeletion) == 0)
		{
			instance->OnPostUpdate();
		}
		++node;
	}
	--m_instanceWalks;
	m_instanceLock.Unlock();
}

// 0x0067F970 folded on PC with DriftZoneMarkerManager::OnOpen
int CameoObjectManager::OnOpen()
{
	SeApp::ms_pSingleton->AddCallback(static_cast<SeManagerBase*>(this), 1);
	SeApp::ms_pSingleton->AddCallback(static_cast<SeManagerBase*>(this), 2);
	return 1;
}

void CameoObjectManager::OnRacerFinished()
{
	if (m_pFlagMan != 0)
	{
		CameoBehaviourFlagman* const flagMan = static_cast<CameoBehaviourFlagman*>(m_pFlagMan->GetBehaviour());
		if (flagMan != 0)
		{
			flagMan->PlayFinishAnimation();
		}
	}
}

SeManagerBase* CameoObjectManager::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

CameoObjectManager::~CameoObjectManager()
{
}

CameoObjectInstanceNode* CameoObjectManager::FindFlagMan()
{
	unsigned int hash = kFnvOffsetBasis;
	for (const char* c = "Cameo_Flagman"; *c != '\0'; ++c)
	{
		hash = hash * kFnvPrime ^ static_cast<int>(*c);
	}
	CameoObjectInstanceNode* found = 0;
	m_instanceLock.Lock();
	++m_instanceWalks;
	m_definitionLock.Lock();
	++m_definitionWalks;
	const SeManagedNodeMap::const_iterator end = m_pDefinitions->end();
	for (SeManagedNodeMap::const_iterator entry = m_pDefinitions->begin(); entry != end; ++entry)
	{
		SeDefinitionNode* const definition = static_cast<SeDefinitionNode*>(entry->second);
		if (definition == 0)
		{
			continue;
		}
		for (unsigned int i = 0; i < definition->GetInstances()->GetSize(); ++i)
		{
			const SePtr<SeInstanceNode> instance(definition->GetInstance(i).Get());
			SeInstanceNode* const node = instance.Get();
			SE_RTTI* const rtti = node->GetSE_RTTIPtr();
			if (rtti->IsA(CameoObjectInstanceNode::m_SE_RTTI) != 0 && node->m_uid == hash)
			{
				found = static_cast<CameoObjectInstanceNode*>(node);
				break;
			}
		}
	}
	--m_definitionWalks;
	m_definitionLock.Unlock();
	--m_instanceWalks;
	m_instanceLock.Unlock();
	return found;
}

void CameoObjectManager::SetUpFlagMan()
{
	CameoObjectInstanceNode* const flagMan = FindFlagMan();
	m_pFlagMan = flagMan;
	if (flagMan != 0)
	{
		flagMan->m_initialBehaviour = CameoObjectInstanceNode::Behaviour_Flagman;
	}
}
