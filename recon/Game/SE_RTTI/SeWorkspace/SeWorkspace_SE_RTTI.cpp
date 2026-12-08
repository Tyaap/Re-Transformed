// The SE_RTTI registrations of SeWorkspace.cpp.

#include "SeWorkspace/Common/SeWorkspaceManager.h"
#include "SeWorkspace/Common/SeWorkspace.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeWorkspace/Common/SeWorkspace_Attributes.h"

SE_RTTI SeWorkspaceManager::m_SE_RTTI("SeWorkspaceManager", &SeManagerBase::m_SE_RTTI, "SeWorkspaceManager", (&SeWorkspaceManager::ms_pSE_RTTI_SINGLETON), sizeof(SeWorkspaceManager), 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<SeWorkspaceManager>, &SePlacementNew<SeWorkspaceManager>, &RttiSlRegisterHandler<SeWorkspaceManager>, &RttiOnCreateObjectFromFile<SeWorkspaceManager>);  // 0x00EBCBA8
SE_RTTI SeWorkspace::m_SE_RTTI("SeWorkspace", &SeDefinitionNode::m_SE_RTTI, "SeWorkspace", reinterpret_cast<SeManagerBase**>(&SeWorkspaceManager::ms_pSE_RTTI_SINGLETON), sizeof(SeWorkspace), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeWorkspace>, &SePlacementNew<SeWorkspace>, &RttiSlRegisterHandler<SeWorkspace>, &RttiOnCreateObjectFromFile<SeWorkspace>);  // 0x00EA18D0
SE_RTTI SeWorkspaceEnd::m_SE_RTTI("SeWorkspaceEnd", &SeDefinitionNode::m_SE_RTTI, "SeWorkspaceEnd", reinterpret_cast<SeManagerBase**>(&SeWorkspaceManager::ms_pSE_RTTI_SINGLETON), sizeof(SeWorkspaceEnd), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeWorkspaceEnd>, &SePlacementNew<SeWorkspaceEnd>, &RttiSlRegisterHandler<SeWorkspaceEnd>, &RttiOnCreateObjectFromFile<SeWorkspaceEnd>);  // 0x00EB0658
