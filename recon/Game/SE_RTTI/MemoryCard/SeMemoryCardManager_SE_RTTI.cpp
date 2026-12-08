// The SE_RTTI registrations of SeMemoryCardManager.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "Libraries/MemoryCard/Common/SeMemoryCardManager.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI SeMemoryCardManager::m_SE_RTTI("SeMemoryCardManager", &SeManagerBase::m_SE_RTTI, "SeMemoryCardManager", reinterpret_cast<SeManagerBase**>(&SeMemoryCardManager::ms_pSE_RTTI_SINGLETON), sizeof(SeMemoryCardManager), 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<SeMemoryCardManager>, &SePlacementNew<SeMemoryCardManager>, &RttiSlRegisterHandler<SeMemoryCardManager>, &RttiOnCreateObjectFromFile<SeMemoryCardManager>);  // 0x00EBA800
