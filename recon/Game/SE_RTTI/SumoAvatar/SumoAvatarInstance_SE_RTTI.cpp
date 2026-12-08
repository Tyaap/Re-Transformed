// The SE_RTTI registrations of SumoAvatarInstance.cpp.

#include "Libraries/SumoAvatar/Common/SumoAvatarInstance.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "Libraries/SumoAvatar/Common/SumoAvatarManager_Attributes.h"

SE_RTTI SumoAvatarInstance::m_SE_RTTI("SumoAvatarInstance", &SeInstanceTransformNode::m_SE_RTTI, "SumoAvatarInstance", reinterpret_cast<SeManagerBase**>(&SumoAvatarManager::ms_pSE_RTTI_SINGLETON), sizeof(SumoAvatarInstance), 352, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SumoAvatarInstance>, &SePlacementNew<SumoAvatarInstance>, &RttiSlRegisterHandler<SumoAvatarInstance>, &RttiOnCreateObjectFromFile<SumoAvatarInstance>);  // 0x00EBB3E0
