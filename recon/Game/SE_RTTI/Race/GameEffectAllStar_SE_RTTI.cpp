// The SE_RTTI registrations of GameEffectAllStar.cpp.

#include "Libraries/Race/Source/RacingGame/CameraEffectNode.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeRender/Common/SeEntity.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

SE_RTTI AllStarFX::CameraEffectNode::m_SE_RTTI("AllStarFX::CameraEffectNode", &SeInstanceEntityNode::m_SE_RTTI, "AllStarFX::CameraEffectNode", 0, 0x1E0, 384, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<AllStarFX::CameraEffectNode>, &SePlacementNew<AllStarFX::CameraEffectNode>, &RttiSlRegisterHandler<AllStarFX::CameraEffectNode>, &RttiOnCreateObjectFromFile<AllStarFX::CameraEffectNode>);  // 0x00EB3118
