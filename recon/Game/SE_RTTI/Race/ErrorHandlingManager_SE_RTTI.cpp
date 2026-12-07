// The SE_RTTI registrations of ErrorHandlingManager.cpp.

#include "Libraries/Race/Source/ErrorHandlingManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

SE_RTTI PopUpManager::m_SE_RTTI("PopUpManager", &SeManagerBase::m_SE_RTTI, "PopUpManager", reinterpret_cast<SeManagerBase**>(&PopUpManager::ms_pSE_RTTI_SINGLETON), 0x184, 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<PopUpManager>, &SePlacementNew<PopUpManager>, &RttiSlRegisterHandler<PopUpManager>, &RttiOnCreateObjectFromFile<PopUpManager>);  // 0x00EB6C90
