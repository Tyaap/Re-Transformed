#include "SeRender/Common/SeSky.h"
#include "SeSkyManager.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeRender/Common/SeEntity.h"

#include "SeSceneGraph/Common/SeTransform.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "SlSceneManager/Common/SlSceneManager.h"
#include "SlSceneManager/Common/SlSceneModel.h"
#include "SeRender/Common/SeWindow.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlModel/Common/SlModel.h"
#include "SeEntitySceneSetup.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlModel/Common/SlModelResource.h"
#include "SlSceneManager/Common/SlSceneEntity.h"
#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlSceneRef.h"
#include "SeCore/Common/SeRTTI.h"

#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeNodeBase.h"

class SeMenu;

SeSkyManager* SeSkyManager::ms_pSE_RTTI_SINGLETON;                // 0x00E9A398

// 0x0079C370 folded into SeBaseClass::OnSeCallback on PC (vtable slot 2; the class's own override)
void SeInstanceSkyNode::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
}

// 0x0052CCC0 folded into SeNodeBase::IsANode on PC (vtable slot 44; the class's own override)
int SeInstanceSkyNode::OnCreatedObjectFromFile()
{
	return 1;
}

SE_RTTI* SeSkyManager::GetSE_RTTIPtr() const
{
	return &SeSkyManager::m_SE_RTTI;
}

SE_RTTI* SeDefinitionSkyNode::GetSE_RTTIPtr() const
{
	return &SeDefinitionSkyNode::m_SE_RTTI;
}

SE_RTTI* SeInstanceSkyNode::GetSE_RTTIPtr() const
{
	return &SeInstanceSkyNode::m_SE_RTTI;
}

void SeSkyManager::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x00538250
{
	m_SE_RTTI.m_pszCategory = "Gfx";
}

void SeDefinitionSkyNode::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x00538260
{
	m_SE_RTTI.m_managerListVisible = 0;
	m_SE_RTTI.m_pszNamePrefix = "SE_SKY_";
}
