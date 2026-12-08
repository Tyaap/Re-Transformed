// The SE_RTTI registrations of SeManagedNode.cpp.

#include "SeCore/Common/SeManagedNode.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeNodeBase.h"

SE_RTTI SeManagedNode::m_SE_RTTI("SeManagedNode", &SeNodeBase::m_SE_RTTI, "SeManagedNode", 0, sizeof(SeManagedNode), 64, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeManagedNode>, &SePlacementNew<SeManagedNode>, &RttiSlRegisterHandler<SeManagedNode>, &RttiOnCreateObjectFromFile<SeManagedNode>);  // 0x00EB9C20
