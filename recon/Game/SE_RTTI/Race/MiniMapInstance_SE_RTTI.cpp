// The SE_RTTI registrations of MiniMapInstance.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "Libraries/Race/Source/InstanceNode.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"

SE_RTTI MiniMap::InstanceNode::m_SE_RTTI("MiniMap::InstanceNode", &SeInstanceNode::m_SE_RTTI, "MiniMap::InstanceNode", 0, 152, 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<MiniMap::InstanceNode>, &SePlacementNew<MiniMap::InstanceNode>, &RttiSlRegisterHandler<MiniMap::InstanceNode>, &RttiOnCreateObjectFromFile<MiniMap::InstanceNode>);  // 0x00EACAF8
