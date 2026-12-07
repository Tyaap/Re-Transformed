// The SE_RTTI registrations of SeArea.cpp.

#include "SeRender/Common/SeAreaManager.h"
#include "SeRender/Common/SeArea.h"
#include "SeRender/Common/SeInstanceAreaNode.h"
#include "SeRender/Common/SeEntity.h"
#include "SeCore/Common/SeRTTI.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

SE_RTTI SeAreaManager::m_SE_RTTI("SeAreaManager", &SeManagerBase::m_SE_RTTI, "SeAreaManager", reinterpret_cast<SeManagerBase**>(&SeAreaManager::ms_pSE_RTTI_SINGLETON), 0xD0, 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<SeAreaManager>, &SePlacementNew<SeAreaManager>, &RttiSlRegisterHandler<SeAreaManager>, &RttiOnCreateObjectFromFile<SeAreaManager>);  // 0x00EB6A30
SE_RTTI SeDefinitionAreaNode::m_SE_RTTI("SeDefinitionAreaNode", &SeDefinitionEntityNode::m_SE_RTTI, "SeDefinitionAreaNode", reinterpret_cast<SeManagerBase**>(&SeAreaManager::ms_pSE_RTTI_SINGLETON), 0xE0, 224, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDefinitionAreaNode>, &SePlacementNew<SeDefinitionAreaNode>, &RttiSlRegisterHandler<SeDefinitionAreaNode>, &RttiOnCreateObjectFromFile<SeDefinitionAreaNode>);  // 0x00EA3ED0
SE_RTTI SeInstanceAreaNode::m_SE_RTTI("SeInstanceAreaNode", &SeInstanceEntityNode::m_SE_RTTI, "SeInstanceAreaNode", reinterpret_cast<SeManagerBase**>(&SeAreaManager::ms_pSE_RTTI_SINGLETON), 0x180, 384, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeInstanceAreaNode>, &SePlacementNew<SeInstanceAreaNode>, &RttiSlRegisterHandler<SeInstanceAreaNode>, &RttiOnCreateObjectFromFile<SeInstanceAreaNode>);  // 0x00E9FD88
