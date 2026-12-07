// The SE_RTTI registrations of SeManagedNode.cpp.

#include "SeCore/Common/SeManagedNode.h"
#include "SeCore/Common/SeRTTI.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeNodeBase.h"

SE_RTTI SeManagedNode::m_SE_RTTI("SeManagedNode", &SeNodeBase::m_SE_RTTI, "SeManagedNode", 0, 0x40, 64, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeManagedNode>, &SePlacementNew<SeManagedNode>, &RttiSlRegisterHandler<SeManagedNode>, &RttiOnCreateObjectFromFile<SeManagedNode>);  // 0x00EB9C20
