#include "SeCore/Common/SeManagerBase.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeRender/Common/SeMaterial.h"

class SeMenu;

SE_RTTI* SeMaterialManager::GetSE_RTTI() const  // 0x0053E9D0
{
	return &SeMaterialManager::m_SE_RTTI;
}

SE_RTTI* SeMaterialManager::GetSE_RTTIPtr() const
{
	return &SeMaterialManager::m_SE_RTTI;
}

SeManagerBase* SeMaterialManager::GetManager() const  // 0x0053E9E0
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeMaterialManager::GetManagerListVisible()  // 0x0053EA00
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeMaterialManager::GetMetaFileSerialise() const  // 0x0053EA10
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeMaterialManager::SetMetaFileSerialise(unsigned int serialise)  // 0x0053EA20
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}
// The editor attribute tables of the classes above: each AddChild names a member, gives its data
// type (SeDataType: a type id in the low byte plus flags; 0x700 opens a group with no data) and,
// for flag words, the bit to edit (fifth argument, -1 for whole values). Generated from the
// disassembly by a script and compiled.
//
// Guessed: the meaning of the SeDataType ids and of the
// AddChild arguments other than name, type and data, AddEnumValue / AddPickerType (unnamed helpers
// named in the request files). Members are reached by offset (AttrAt).

void SeMaterialManager::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszCategory = "Gfx";
	attributes->AddChild("Debug_Update", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_debugUpdate, 1, 0, -1, 0);
}
