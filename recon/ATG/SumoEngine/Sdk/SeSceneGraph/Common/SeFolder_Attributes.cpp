#include "SeDefinitionFolderNode.h"
#include "SeFolder.h"
#include "SeInstanceFolderNode.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeTransform.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeCore/Common/SeCreateNode.h"
#include "SeCore/Common/SeRttiTemplates.h"

void SeFolderManager::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x00568C20
{
	m_SE_RTTI.m_pszCategory = "Core";
}

void SeDefinitionFolderNode::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x00568C30
{
	m_SE_RTTI.m_pszCategory = "Core";
}

void SeInstanceFolderNode::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x00568C40
{
	m_SE_RTTI.m_pszCategory = "Core";
}
