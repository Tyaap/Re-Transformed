// The SE_RTTI registrations of SeTimeLinePerformAction.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "ATG/SumoEngine/Sdk/SeUtils/Common/SeTimeLinePerformAction.h"
#include "SeUtils/Common/SeTimeLineNodes.h"

#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

#include "SeUtils/Common/SeTimeLineManager.h"

SE_RTTI SeDefinitionTimeLinePerformAction::m_SE_RTTI("SeDefinitionTimeLinePerformAction", &SeDefinitionTimeLineEventBaseNode::m_SE_RTTI, "SeDefinitionTimeLinePerformAction", reinterpret_cast<SeManagerBase**>(&SeTimeLineManager::ms_pSE_RTTI_SINGLETON), 0x90, 144, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDefinitionTimeLinePerformAction>, &SePlacementNew<SeDefinitionTimeLinePerformAction>, &RttiSlRegisterHandler<SeDefinitionTimeLinePerformAction>, &RttiOnCreateObjectFromFile<SeDefinitionTimeLinePerformAction>);  // 0x00E9EA88
SE_RTTI SeInstanceTimeLinePerformAction::m_SE_RTTI("SeInstanceTimeLinePerformAction", &SeInstanceTimeLineEventNodeBase::m_SE_RTTI, "SeInstanceTimeLinePerformAction", reinterpret_cast<SeManagerBase**>(&SeTimeLineManager::ms_pSE_RTTI_SINGLETON), 0x110, 160, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeInstanceTimeLinePerformAction>, &SePlacementNew<SeInstanceTimeLinePerformAction>, &RttiSlRegisterHandler<SeInstanceTimeLinePerformAction>, &RttiOnCreateObjectFromFile<SeInstanceTimeLinePerformAction>);  // 0x00EAAE78
