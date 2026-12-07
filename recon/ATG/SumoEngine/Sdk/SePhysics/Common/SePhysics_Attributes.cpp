// SePhysics_Attributes.cpp: split from SePhysicsManager.cpp (the Wii U object SePhysics_Attributes holds these functions).
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeApp.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SePhysicsManager.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
#include "SlMemory/Common/SlMemory.h"
#include <new>
#include <string.h>
#include "SlPhysics/Common/Shared/SlPhysicsArray.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

void SePhysicsManager::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x0052AA40
{
	m_SE_RTTI.m_pszCategory = "Physics";
}
