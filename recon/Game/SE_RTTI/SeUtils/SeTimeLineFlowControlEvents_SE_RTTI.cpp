// The SE_RTTI registrations of SeTimeLineFlowControlEvents.cpp.

#include "SeUtils/Common/SeTimeLineFlowControlEvents.h"
#include "SeUtils/Common/SeTimeLineNodes.h"

#include "SeCore/Common/SeRTTI.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

#include "SeUtils/Common/SeTimeLineManager.h"

SE_RTTI SeDefinitionTimeLineFlowControlEvent::m_SE_RTTI("SeDefinitionTimeLineFlowControlEvent", &SeDefinitionTimeLineEventBaseNode::m_SE_RTTI, "SeDefinitionTimeLineFlowControlEvent", reinterpret_cast<SeManagerBase**>(&SeTimeLineManager::ms_pSE_RTTI_SINGLETON), 0x98, 144, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDefinitionTimeLineFlowControlEvent>, &SePlacementNew<SeDefinitionTimeLineFlowControlEvent>, &RttiSlRegisterHandler<SeDefinitionTimeLineFlowControlEvent>, &RttiOnCreateObjectFromFile<SeDefinitionTimeLineFlowControlEvent>);  // 0x00EAB338
SE_RTTI SeInstanceTimeLineFlowControlEvent::m_SE_RTTI("SeInstanceTimeLineFlowControlEvent", &SeInstanceTimeLineEventNodeBase::m_SE_RTTI, "SeInstanceTimeLineFlowControlEvent", reinterpret_cast<SeManagerBase**>(&SeTimeLineManager::ms_pSE_RTTI_SINGLETON), 0xA4, 160, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeInstanceTimeLineFlowControlEvent>, &SePlacementNew<SeInstanceTimeLineFlowControlEvent>, &RttiSlRegisterHandler<SeInstanceTimeLineFlowControlEvent>, &RttiOnCreateObjectFromFile<SeInstanceTimeLineFlowControlEvent>);  // 0x00EB8458
