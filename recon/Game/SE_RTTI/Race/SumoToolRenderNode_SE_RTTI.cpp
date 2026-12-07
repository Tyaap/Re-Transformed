// The SE_RTTI registrations of SumoToolRenderNode.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "Libraries/Race/Source/Frontend/SumoToolRenderNode.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"

SE_RTTI SumoToolRenderNode::m_SE_RTTI("SumoToolRenderNode", &SeInstanceNode::m_SE_RTTI, "SumoToolRenderNode", 0, 0x8C, 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SumoToolRenderNode>, &SePlacementNew<SumoToolRenderNode>, &RttiSlRegisterHandler<SumoToolRenderNode>, &RttiOnCreateObjectFromFile<SumoToolRenderNode>);  // 0x00EA0708
