// The SE_RTTI registrations of SeProject.cpp.

#include "SeWorkspace/Common/SeProjectManager.h"
#include "SeWorkspace/Common/SeProject.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeCore/Common/SeRTTI.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeWorkspace/Common/SeProject_Attributes.h"

SE_RTTI SeProjectManager::m_SE_RTTI("SeProjectManager", &SeManagerBase::m_SE_RTTI, "SeProjectManager", reinterpret_cast<SeManagerBase**>(&SeProjectManager::ms_pSE_RTTI_SINGLETON), 0xD0, 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<SeProjectManager>, &SePlacementNew<SeProjectManager>, &RttiSlRegisterHandler<SeProjectManager>, &RttiOnCreateObjectFromFile<SeProjectManager>);  // 0x00EBB648
SE_RTTI SeProject::m_SE_RTTI("SeProject", &SeDefinitionNode::m_SE_RTTI, "SeProject", reinterpret_cast<SeManagerBase**>(&SeProjectManager::ms_pSE_RTTI_SINGLETON), 0xC0, 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeProject>, &SePlacementNew<SeProject>, &RttiSlRegisterHandler<SeProject>, &RttiOnCreateObjectFromFile<SeProject>);  // 0x00EB7D30
SE_RTTI SeProjectEnd::m_SE_RTTI("SeProjectEnd", &SeDefinitionNode::m_SE_RTTI, "SeProjectEnd", reinterpret_cast<SeManagerBase**>(&SeProjectManager::ms_pSE_RTTI_SINGLETON), 0x80, 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeProjectEnd>, &SePlacementNew<SeProjectEnd>, &RttiSlRegisterHandler<SeProjectEnd>, &RttiOnCreateObjectFromFile<SeProjectEnd>);  // 0x00E9FB28
