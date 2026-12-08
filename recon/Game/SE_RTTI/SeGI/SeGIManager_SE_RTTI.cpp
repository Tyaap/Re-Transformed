// The SE_RTTI registrations of SeGIManager.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SeGI/Common/SeGIManager.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI SeGIManager::m_SE_RTTI("SeGIManager", &SeManagerBase::m_SE_RTTI, "SeGIManager", reinterpret_cast<SeManagerBase**>(&SeGIManager::ms_pSE_RTTI_SINGLETON), sizeof(SeGIManager), 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<SeGIManager>, &SePlacementNew<SeGIManager>, &RttiSlRegisterHandler<SeGIManager>, &RttiOnCreateObjectFromFile<SeGIManager>);  // 0x00E9B640
