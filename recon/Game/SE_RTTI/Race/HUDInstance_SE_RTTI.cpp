// The SE_RTTI registrations of HUDInstance.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "Libraries/Race/Source/DisplayListNode.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"

SE_RTTI HUD::DisplayListNode::m_SE_RTTI("HUD::DisplayListNode", &SeInstanceNode::m_SE_RTTI, "HUD::DisplayListNode", 0, 0x88, 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<HUD::DisplayListNode>, &SePlacementNew<HUD::DisplayListNode>, &RttiSlRegisterHandler<HUD::DisplayListNode>, &RttiOnCreateObjectFromFile<HUD::DisplayListNode>);  // 0x00EBAF20
