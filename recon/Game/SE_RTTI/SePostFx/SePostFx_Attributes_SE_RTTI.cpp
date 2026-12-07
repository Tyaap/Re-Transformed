// The SE_RTTI registrations of SePostFx_Attributes.cpp.

#include "SePostFx/Common/SePostFxManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

SE_RTTI SePostFxManager::m_SE_RTTI("SePostFxManager", &SeManagerBase::m_SE_RTTI, "SePostFxManager", reinterpret_cast<SeManagerBase**>(&SePostFxManager::ms_pSE_RTTI_SINGLETON), 0xD0, 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<SePostFxManager>, &SePlacementNew<SePostFxManager>, &RttiSlRegisterHandler<SePostFxManager>, &RttiOnCreateObjectFromFile<SePostFxManager>);  // 0x00EAFF38
