#include "SeAreaManager.h"
#include "SeArea.h"
#include "SeInstanceAreaNode.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeEntity.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeCreateNode.h"
#include "SeCore/Common/SeRttiTemplates.h"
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
