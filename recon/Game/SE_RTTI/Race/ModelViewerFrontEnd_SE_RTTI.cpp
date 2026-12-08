// The SE_RTTI registrations of ModelViewerFrontEnd.cpp.

#include "Libraries/Race/Source/ModelViewerFrontEnd.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI ModelViewer_FrontEndManager::m_SE_RTTI("ModelViewer_FrontEndManager", &SeManagerBase::m_SE_RTTI, "ModelViewer_FrontEndManager", (&ModelViewer_FrontEndManager::ms_pSE_RTTI_SINGLETON), sizeof(ModelViewer_FrontEndManager), 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<ModelViewer_FrontEndManager>, &SePlacementNew<ModelViewer_FrontEndManager>, &RttiSlRegisterHandler<ModelViewer_FrontEndManager>, &RttiOnCreateObjectFromFile<ModelViewer_FrontEndManager>);  // 0x00EA7A38
