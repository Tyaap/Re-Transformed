#include "SeLocator.h"
#include "SeLocatorManager.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeTransform.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeCreateNode.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeNodeBase.h"

void SeLocatorManager::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x00565810
{
	m_SE_RTTI.m_pszCategory = "Gfx";
}

void SeDefinitionLocatorNode::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x00565820
{
	m_SE_RTTI.m_pszNamePrefix = "SE_LOCATOR_";
}
