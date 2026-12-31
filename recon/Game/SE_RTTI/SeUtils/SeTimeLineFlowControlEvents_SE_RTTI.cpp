// The SE_RTTI registrations of SeTimeLineFlowControlEvents.cpp.

#include "SeUtils/Common/SeTimeLineFlowControlEvents.h"
#include "SeUtils/Common/SeTimeLineNodes.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeUtils/Common/SeTimeLineManager.h"

SE_RTTI_DEFINE(SeDefinitionTimeLineFlowControlEvent, SeDefinitionTimeLineEventBaseNode, SeTimeLineManager);  // 0x00EAB338
SE_RTTI_DEFINE(SeInstanceTimeLineFlowControlEvent, SeInstanceTimeLineEventNodeBase, SeTimeLineManager);  // 0x00EB8458
