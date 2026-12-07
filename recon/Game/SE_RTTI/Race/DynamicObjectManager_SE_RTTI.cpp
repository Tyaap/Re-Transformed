// The SE_RTTI registrations of DynamicObjectManager.cpp.

#include "Libraries/Race/Source/DynamicObjectManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

SE_RTTI DynamicObjectManager::m_SE_RTTI("DynamicObjectManager", &SeManagerBase::m_SE_RTTI, "DynamicObjectManager", reinterpret_cast<SeManagerBase**>(&DynamicObjectManager::ms_pSE_RTTI_SINGLETON), 0xD4, 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<DynamicObjectManager>, &SePlacementNew<DynamicObjectManager>, &RttiSlRegisterHandler<DynamicObjectManager>, &RttiOnCreateObjectFromFile<DynamicObjectManager>);  // 0x00EB9040
