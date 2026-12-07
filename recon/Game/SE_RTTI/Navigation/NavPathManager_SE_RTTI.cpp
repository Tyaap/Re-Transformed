// The SE_RTTI registrations of NavPathManager.cpp.

#include "Libraries/Navigation/Game/Source/NavPathManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

SE_RTTI NavPathManager::m_SE_RTTI("NavPathManager", &SeManagerBase::m_SE_RTTI, "NavPathManager", (&NavPathManager::ms_pSE_RTTI_SINGLETON), 0xD0, 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<NavPathManager>, &SePlacementNew<NavPathManager>, &RttiSlRegisterHandler<NavPathManager>, &RttiOnCreateObjectFromFile<NavPathManager>);  // 0x00EA2BD0
