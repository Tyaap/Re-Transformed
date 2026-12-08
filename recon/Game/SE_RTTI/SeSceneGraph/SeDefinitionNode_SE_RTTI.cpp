// The SE_RTTI registrations of SeDefinitionNode.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI SeDefinitionNode::m_SE_RTTI("SeDefinitionNode", &SeGraphNode::m_SE_RTTI, "SeDefinitionNode", 0, sizeof(SeDefinitionNode), 104, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDefinitionNode>, &SePlacementNew<SeDefinitionNode>, &RttiSlRegisterHandler<SeDefinitionNode>, &RttiOnCreateObjectFromFile<SeDefinitionNode>);  // 0x00EB5270
