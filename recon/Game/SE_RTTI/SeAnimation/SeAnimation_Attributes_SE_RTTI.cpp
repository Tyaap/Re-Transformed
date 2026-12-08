// The SE_RTTI registrations of SeAnimation_Attributes.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SeAnimation/Common/SeAnimationManager.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI SeAnimationManager::m_SE_RTTI("SeAnimationManager", &SeManagerBase::m_SE_RTTI, "SeAnimationManager", reinterpret_cast<SeManagerBase**>(&SeAnimationManager::ms_pSE_RTTI_SINGLETON), sizeof(SeAnimationManager), 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<SeAnimationManager>, &SePlacementNew<SeAnimationManager>, &RttiSlRegisterHandler<SeAnimationManager>, &RttiOnCreateObjectFromFile<SeAnimationManager>);  // 0x00EA1D90
