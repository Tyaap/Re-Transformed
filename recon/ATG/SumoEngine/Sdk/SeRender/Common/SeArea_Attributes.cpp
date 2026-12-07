// SeArea_Attributes.cpp: split from SeArea.cpp (the Wii U object SeArea_Attributes holds these functions).
#include "SeAreaManager.h"
#include "SeRender/Common/SeArea.h"
#include "SeInstanceAreaNode.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeRender/Common/SeEntity.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeRTTI.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeNodeBase.h"

void SeAreaManager::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x0053E980
{
	m_SE_RTTI.m_pszCategory = "Gfx";
}

void SeDefinitionAreaNode::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x0053E990
{
	m_SE_RTTI.m_managerListVisible = 0;
	m_SE_RTTI.m_pszNamePrefix = "SE_AREA_";
}
