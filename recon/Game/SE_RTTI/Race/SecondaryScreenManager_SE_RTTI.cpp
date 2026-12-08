// The SE_RTTI registrations of SecondaryScreenManager.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "Libraries/Race/Source/SecondaryScreenManager.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI SecondaryScreenManager::m_SE_RTTI("SecondaryScreenManager", &SeManagerBase::m_SE_RTTI, "SecondaryScreenManager", reinterpret_cast<SeManagerBase**>(&SecondaryScreenManager::ms_pSE_RTTI_SINGLETON), sizeof(SecondaryScreenManager), 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<SecondaryScreenManager>, &SePlacementNew<SecondaryScreenManager>, &RttiSlRegisterHandler<SecondaryScreenManager>, &RttiOnCreateObjectFromFile<SecondaryScreenManager>);  // 0x00EAA038
