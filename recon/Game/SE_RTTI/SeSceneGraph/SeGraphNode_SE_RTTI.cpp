// The SE_RTTI registrations of SeGraphNode.cpp.

#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeManagedNode.h"

SE_RTTI SeGraphNode::m_SE_RTTI("SeGraphNode", &SeManagedNode::m_SE_RTTI, "SeGraphNode", 0, sizeof(SeGraphNode), 64, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeGraphNode>, &SePlacementNew<SeGraphNode>, &RttiSlRegisterHandler<SeGraphNode>, &RttiOnCreateObjectFromFile<SeGraphNode>);  // 0x00EAC3D8
