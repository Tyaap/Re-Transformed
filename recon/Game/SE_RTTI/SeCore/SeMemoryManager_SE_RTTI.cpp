// The SE_RTTI registrations of SeMemoryManager.cpp.

#include "SeCore/Common/SeMemoryManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

SE_RTTI SeMemoryManager::m_SE_RTTI("SeMemoryManager", &SeManagerBase::m_SE_RTTI, "SeMemoryManager", (&SeMemoryManager::ms_pSE_RTTI_SINGLETON), 0xD4, 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<SeMemoryManager>, &SePlacementNew<SeMemoryManager>, &RttiSlRegisterHandler<SeMemoryManager>, &RttiOnCreateObjectFromFile<SeMemoryManager>);  // 0x00EAA298
