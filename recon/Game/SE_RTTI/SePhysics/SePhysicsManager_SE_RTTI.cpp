// The SE_RTTI registrations of SePhysicsManager.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

SE_RTTI SePhysicsManager::m_SE_RTTI("SePhysicsManager", &SeManagerBase::m_SE_RTTI, "SePhysicsManager", reinterpret_cast<SeManagerBase**>(&SePhysicsManager::ms_pSE_RTTI_SINGLETON), 0x330, 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<SePhysicsManager>, &SePlacementNew<SePhysicsManager>, &RttiSlRegisterHandler<SePhysicsManager>, &RttiOnCreateObjectFromFile<SePhysicsManager>);  // 0x00E9AA58
