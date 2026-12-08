// The SE_RTTI registrations of SoftResetManager.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "Libraries/Race/Source/SoftResetManager.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI SoftResetManager::m_SE_RTTI("SoftResetManager", &SeManagerBase::m_SE_RTTI, "SoftResetManager", reinterpret_cast<SeManagerBase**>(&SoftResetManager::ms_pSE_RTTI_SINGLETON), sizeof(SoftResetManager), 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<SoftResetManager>, &SePlacementNew<SoftResetManager>, &RttiSlRegisterHandler<SoftResetManager>, &RttiOnCreateObjectFromFile<SoftResetManager>);  // 0x00EBEA88
