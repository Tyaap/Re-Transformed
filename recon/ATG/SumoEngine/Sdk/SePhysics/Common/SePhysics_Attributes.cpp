#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeApp.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SePhysicsManager.h"
#include "SlPhysics/Common/SlPhysicsManagerClass.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlPhysics/Common/Shared/SlPhysicsArray.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeCore/Common/SeRttiTemplates.h"
#include <new>
#include <string.h>

void SePhysicsManager::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x0052AA40
{
	m_SE_RTTI.m_pszCategory = "Physics";
}
