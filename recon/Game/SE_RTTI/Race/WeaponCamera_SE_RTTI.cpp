// The SE_RTTI registrations of WeaponCamera.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "Libraries/Race/Source/RacingGame/WeaponCamera.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"

SE_RTTI WeaponCamera::m_SE_RTTI("WeaponCamera", &SeInstanceNode::m_SE_RTTI, "WeaponCamera", 0, 0x1D0, 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<WeaponCamera>, &SePlacementNew<WeaponCamera>, &RttiSlRegisterHandler<WeaponCamera>, &RttiOnCreateObjectFromFile<WeaponCamera>);  // 0x00EA70B8
