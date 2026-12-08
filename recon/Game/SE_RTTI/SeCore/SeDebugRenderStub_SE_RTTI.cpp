// The SE_RTTI registrations of SeDebugRenderStub.cpp.

#include "SeCore/Common/SeDebugRenderManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI SeDebugRenderManager::m_SE_RTTI("SeDebugRenderManager", &SeManagerBase::m_SE_RTTI, "SeDebugRenderManager", reinterpret_cast<SeManagerBase**>(&SeDebugRenderManager::ms_pSE_RTTI_SINGLETON), sizeof(SeDebugRenderManager), 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<SeDebugRenderManager>, &SePlacementNew<SeDebugRenderManager>, &RttiSlRegisterHandler<SeDebugRenderManager>, &RttiOnCreateObjectFromFile<SeDebugRenderManager>);  // 0x00EA32F0
