// The SE_RTTI registrations of cFrontEndManager.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

SE_RTTI cFrontEndManager::m_SE_RTTI("cFrontEndManager", &SeManagerBase::m_SE_RTTI, "cFrontEndManager", reinterpret_cast<SeManagerBase**>(&cFrontEndManager::ms_pSE_RTTI_SINGLETON), 0x2438, 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject< ::cFrontEndManager>, &SePlacementNew< ::cFrontEndManager>, &RttiSlRegisterHandler< ::cFrontEndManager>, &RttiOnCreateObjectFromFile< ::cFrontEndManager>);  // 0x00EA5DB8
