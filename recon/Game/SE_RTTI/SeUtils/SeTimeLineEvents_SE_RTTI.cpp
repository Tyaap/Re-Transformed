// The SE_RTTI registrations of SeTimeLineEvents.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeUtils/Common/SeTimeLineManager.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeUtils/Common/SeTimeLineNodes.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"

SE_RTTI_DEFINE(SeDefinitionTimeLineEventBaseNode, SeDefinitionNode, SeTimeLineManager);  // 0x00EB3840
SE_RTTI_DEFINE(SeDefinitionTimeLineEventNode, SeDefinitionTimeLineEventBaseNode, SeTimeLineManager);  // 0x00E9BB00
SE_RTTI_DEFINE(SeInstanceTimeLineEventNodeBase, SeInstanceNode, SeTimeLineManager);  // 0x00EB16F8
SE_RTTI_DEFINE(SeInstanceTimeLineEventNode, SeInstanceTimeLineEventNodeBase, SeTimeLineManager);  // 0x00EA7C98
