#include "SeEntityShadow.h"
#include "SeEntityShadowManager.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeEntity.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeCreateNode.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeNodeBase.h"

void SeEntityShadowManager::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x0054C220
{
	m_SE_RTTI.m_pszCategory = "Gfx";
}
