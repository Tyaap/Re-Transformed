// The SE_RTTI registrations of JumboMapHUD.cpp.

#include "Libraries/Race/Source/JumboMapHUD.h"
#include "SeCore/Common/SeRTTI.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"

SE_RTTI JumboMapHUD::m_SE_RTTI("JumboMapHUD", &SeInstanceNode::m_SE_RTTI, "JumboMapHUD", 0, 0x3E0, 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<JumboMapHUD>, &SePlacementNew<JumboMapHUD>, &RttiSlRegisterHandler<JumboMapHUD>, &RttiOnCreateObjectFromFile<JumboMapHUD>);  // 0x00EB2538
