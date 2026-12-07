// The SE_RTTI registrations of SeTimeLineEvents.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

#include "SeUtils/Common/SeTimeLineManager.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeUtils/Common/SeTimeLineNodes.h"

#include "SeSceneGraph/Common/SeInstanceNode.h"

SE_RTTI SeDefinitionTimeLineEventBaseNode::m_SE_RTTI("SeDefinitionTimeLineEventBaseNode", &SeDefinitionNode::m_SE_RTTI, "SeDefinitionTimeLineEventBaseNode", reinterpret_cast<SeManagerBase**>(&SeTimeLineManager::ms_pSE_RTTI_SINGLETON), 0x90, 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDefinitionTimeLineEventBaseNode>, &SePlacementNew<SeDefinitionTimeLineEventBaseNode>, &RttiSlRegisterHandler<SeDefinitionTimeLineEventBaseNode>, &RttiOnCreateObjectFromFile<SeDefinitionTimeLineEventBaseNode>);  // 0x00EB3840
SE_RTTI SeDefinitionTimeLineEventNode::m_SE_RTTI("SeDefinitionTimeLineEventNode", &SeDefinitionTimeLineEventBaseNode::m_SE_RTTI, "SeDefinitionTimeLineEventNode", reinterpret_cast<SeManagerBase**>(&SeTimeLineManager::ms_pSE_RTTI_SINGLETON), 0xD0, 144, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDefinitionTimeLineEventNode>, &SePlacementNew<SeDefinitionTimeLineEventNode>, &RttiSlRegisterHandler<SeDefinitionTimeLineEventNode>, &RttiOnCreateObjectFromFile<SeDefinitionTimeLineEventNode>);  // 0x00E9BB00
SE_RTTI SeInstanceTimeLineEventNodeBase::m_SE_RTTI("SeInstanceTimeLineEventNodeBase", &SeInstanceNode::m_SE_RTTI, "SeInstanceTimeLineEventNodeBase", reinterpret_cast<SeManagerBase**>(&SeTimeLineManager::ms_pSE_RTTI_SINGLETON), 0xA0, 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeInstanceTimeLineEventNodeBase>, &SePlacementNew<SeInstanceTimeLineEventNodeBase>, &RttiSlRegisterHandler<SeInstanceTimeLineEventNodeBase>, &RttiOnCreateObjectFromFile<SeInstanceTimeLineEventNodeBase>);  // 0x00EB16F8
SE_RTTI SeInstanceTimeLineEventNode::m_SE_RTTI("SeInstanceTimeLineEventNode", &SeInstanceTimeLineEventNodeBase::m_SE_RTTI, "SeInstanceTimeLineEventNode", reinterpret_cast<SeManagerBase**>(&SeTimeLineManager::ms_pSE_RTTI_SINGLETON), 0xC0, 160, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeInstanceTimeLineEventNode>, &SePlacementNew<SeInstanceTimeLineEventNode>, &RttiSlRegisterHandler<SeInstanceTimeLineEventNode>, &RttiOnCreateObjectFromFile<SeInstanceTimeLineEventNode>);  // 0x00EA7C98
