#include "SeCore/Common/SeRTTI.h"
#include "SeInputManager.h"

void SeInputManager::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x00515CF0
{
	m_SE_RTTI.m_pszCategory = "Core";
}
