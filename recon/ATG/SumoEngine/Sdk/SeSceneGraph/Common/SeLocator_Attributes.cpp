// SeLocator_Attributes.cpp: split from SeLocator.cpp (the Wii U object SeLocator_Attributes holds these functions).
#include "SeSceneGraph/Common/SeLocator.h"

#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeLocatorManager.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeSceneGraph/Common/SeTransform.h"

#include "SlMemory/Common/SlMemory.h"
#include "SeCore/Common/SeRTTI.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeNodeBase.h"

void SeLocatorManager::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x00565810
{
	m_SE_RTTI.m_pszCategory = "Gfx";
}

void SeDefinitionLocatorNode::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x00565820
{
	m_SE_RTTI.m_pszNamePrefix = "SE_LOCATOR_";
}
