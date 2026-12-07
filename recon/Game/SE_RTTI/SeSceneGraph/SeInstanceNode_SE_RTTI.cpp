// The SE_RTTI registrations of SeInstanceNode.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

SE_RTTI SeInstanceNode::m_SE_RTTI("SeInstanceNode", &SeGraphNode::m_SE_RTTI, "SeInstanceNode", 0, 0x80, 104, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeInstanceNode>, &SePlacementNew<SeInstanceNode>, &RttiSlRegisterHandler<SeInstanceNode>, &RttiOnCreateObjectFromFile<SeInstanceNode>);  // 0x00EAD218
