// The SE_RTTI registrations of SeTimeLineNodes.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeUtils/Common/SeTimeLineNodes.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeUtils/Common/SeTimeLineManager.h"
#include "SeUtils/Common/SeDefinitionTimelineNode.h"

SE_RTTI_DEFINE(SeDefinitionTimelineNode, SeDefinitionNode, SeTimeLineManager);  // 0x00E9E368
SE_RTTI_DEFINE(SeInstanceTimelineNode, SeInstanceNode, SeTimeLineManager);  // 0x00E9BFC0
