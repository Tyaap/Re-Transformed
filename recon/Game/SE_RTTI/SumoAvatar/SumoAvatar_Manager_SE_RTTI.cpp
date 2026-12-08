// The SE_RTTI registrations of SumoAvatar_Manager.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "Libraries/SumoAvatar/Common/SumoAvatarManager_Attributes.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI SumoAvatarManager::m_SE_RTTI("SumoAvatarManager", &SeManagerBase::m_SE_RTTI, "SumoAvatarManager", reinterpret_cast<SeManagerBase**>(&SumoAvatarManager::ms_pSE_RTTI_SINGLETON), sizeof(SumoAvatarManager), 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<SumoAvatarManager>, &SePlacementNew<SumoAvatarManager>, &RttiSlRegisterHandler<SumoAvatarManager>, &RttiOnCreateObjectFromFile<SumoAvatarManager>);  // 0x00EB7AD0
