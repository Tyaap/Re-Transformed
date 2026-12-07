// The SE_RTTI registrations of HUDVersusOverlay.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "Libraries/Race/Source/HUDOverlayDisplayListNode.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"

SE_RTTI HUD::HUDOverlayDisplayListNode::m_SE_RTTI("HUD::HUDOverlayDisplayListNode", &SeInstanceNode::m_SE_RTTI, "HUD::HUDOverlayDisplayListNode", 0, 0x88, 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<HUD::HUDOverlayDisplayListNode>, &SePlacementNew<HUD::HUDOverlayDisplayListNode>, &RttiSlRegisterHandler<HUD::HUDOverlayDisplayListNode>, &RttiOnCreateObjectFromFile<HUD::HUDOverlayDisplayListNode>);  // 0x00EBD2C8
