// The SE_RTTI registrations of WeaponPodManager.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "Libraries/WeaponPodManager/Common/Source/WeaponPodManager.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

SE_RTTI WeaponPodManager::m_SE_RTTI("WeaponPodManager", &SeManagerBase::m_SE_RTTI, "WeaponPodManager", reinterpret_cast<SeManagerBase**>(&WeaponPodManager::ms_pSE_RTTI_SINGLETON), 0xB30, 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<WeaponPodManager>, &SePlacementNew<WeaponPodManager>, &RttiSlRegisterHandler<WeaponPodManager>, &RttiOnCreateObjectFromFile<WeaponPodManager>);  // 0x00EB5730
