// The SE_RTTI registrations of SeMessageManager.cpp.

#include "SeCore/Common/SeMessageManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

SE_RTTI SeMessageManager::m_SE_RTTI("SeMessageManager", &SeManagerBase::m_SE_RTTI, "SeMessageManager", reinterpret_cast<SeManagerBase**>(&SeMessageManager::ms_pSE_RTTI_SINGLETON), 0x21C, 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<SeMessageManager>, &SePlacementNew<SeMessageManager>, &RttiSlRegisterHandler<SeMessageManager>, &RttiOnCreateObjectFromFile<SeMessageManager>);  // 0x00EA6018
