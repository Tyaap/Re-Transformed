// The SE_RTTI registrations of TriggerPhantomManager.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomManager.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI TriggerPhantomManager::m_SE_RTTI("TriggerPhantomManager", &SeManagerBase::m_SE_RTTI, "TriggerPhantomManager", reinterpret_cast<SeManagerBase**>(&TriggerPhantomManager::ms_pSE_RTTI_SINGLETON), sizeof(TriggerPhantomManager), 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<TriggerPhantomManager>, &SePlacementNew<TriggerPhantomManager>, &RttiSlRegisterHandler<TriggerPhantomManager>, &RttiOnCreateObjectFromFile<TriggerPhantomManager>);  // 0x00EB29F8
