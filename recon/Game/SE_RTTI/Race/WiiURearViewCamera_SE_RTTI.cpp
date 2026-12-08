// The SE_RTTI registrations of WiiURearViewCamera.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "Libraries/Race/Source/RacingGame/WiiURearViewCamera.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"

SE_RTTI WiiURearViewCamera::m_SE_RTTI("WiiURearViewCamera", &SeInstanceNode::m_SE_RTTI, "WiiURearViewCamera", 0, sizeof(WiiURearViewCamera), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<WiiURearViewCamera>, &SePlacementNew<WiiURearViewCamera>, &RttiSlRegisterHandler<WiiURearViewCamera>, &RttiOnCreateObjectFromFile<WiiURearViewCamera>);  // 0x00EBBD68
