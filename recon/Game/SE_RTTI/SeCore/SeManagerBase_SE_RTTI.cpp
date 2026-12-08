// The SE_RTTI registrations of SeManagerBase.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI SeManagerBase::m_SE_RTTI("SeManagerBase", &SeNodeBase::m_SE_RTTI, "SeManagerBase", (&SeManagerBase::ms_pSE_RTTI_SINGLETON), sizeof(SeManagerBase), 64, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<SeManagerBase>, &SePlacementNew<SeManagerBase>, &RttiSlRegisterHandler<SeManagerBase>, &RttiOnCreateObjectFromFile<SeManagerBase>);  // 0x00EB1BB8
