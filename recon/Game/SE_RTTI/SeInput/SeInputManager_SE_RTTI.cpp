// The SE_RTTI registrations of SeInputManager.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SeInput/Common/SeInputManager.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

SE_RTTI SeInputManager::m_SE_RTTI("SeInputManager", &SeManagerBase::m_SE_RTTI, "SeInputManager", (&SeInputManager::ms_pSE_RTTI_SINGLETON), 0xD4, 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<SeInputManager>, &SePlacementNew<SeInputManager>, &RttiSlRegisterHandler<SeInputManager>, &RttiOnCreateObjectFromFile<SeInputManager>);  // 0x00EAB7F8
