// The SE_RTTI registrations of SeParticleManager.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SeParticle/Common/SeParticleManager.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI SeParticleManager::m_SE_RTTI("SeParticleManager", &SeManagerBase::m_SE_RTTI, "SeParticleManager", reinterpret_cast<SeManagerBase**>(&SeParticleManager::ms_pSE_RTTI_SINGLETON), sizeof(SeParticleManager), 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<SeParticleManager>, &SePlacementNew<SeParticleManager>, &RttiSlRegisterHandler<SeParticleManager>, &RttiOnCreateObjectFromFile<SeParticleManager>);  // 0x00EAB0D8
