// SeFolder_Attributes.cpp: split from SeFolder.cpp (the Wii U object SeFolder_Attributes holds these functions).
#include "SeDefinitionFolderNode.h"
#include "SeSceneGraph/Common/SeFolder.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeInstanceFolderNode.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SlMemory/Common/SlMemory.h"

#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeManagerBase.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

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
