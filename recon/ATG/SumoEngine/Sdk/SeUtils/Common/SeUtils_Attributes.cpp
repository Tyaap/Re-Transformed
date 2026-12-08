#include "SeCore/Common/SeManagerBase.h"
#include "SeCore/Common/SeMessageManager.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeUtilsManager.h"
#include "SeRender/Common/SeWindow.h"
#include "SeCore/Common/SeNodeRelease.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlUtils/Common/SlUtilsAllocator.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeGlobalNodeStateDirtyFlags_v2.h"
#include <new>
#include <string.h>

void SeUtilsManager::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x00577600
{
	m_SE_RTTI.m_pszCategory = "Utils";
}
