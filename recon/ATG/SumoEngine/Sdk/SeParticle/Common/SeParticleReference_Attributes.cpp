#include "SeCore/Common/SeAttribute.h"
#include "SeParticle/Common/SeParticleReference_Attributes.h"
#include "SeParticle/Common/SeParticleReference.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeParticle/Common/SeParticleSystem.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include <new>
#include "SlMemory/Common/SlMemory.h"
#include "SlCore/Common/SlStringT.h"
#include "SeCore/Common/SeManagerBase.h"
#include "ATG/SumoEngine/Sdk/SePostFx/Common/SlLensFlareState.h"

// The editor attribute tables of the classes above: each AddChild names a member, gives its data
// type (SeDataType: a type id in the low byte plus flags; 0x700 opens a group with no data) and,
// for flag words, the bit to edit (fifth argument, -1 for whole values). Generated from the
// disassembly by a script and compiled.
//
// Guessed: the meaning of the SeDataType ids and of the
// AddChild arguments other than name, type and data, AddEnumValue / AddPickerType (unnamed helpers
// named in the request files).

class SeMenu;

void SeInstanceParticleReferenceNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	attributes->AddChild("ColourAdd", SeDataType(16, 0, 0x7FFFFFFF), &m_colourAdd, 1, -1, -1, 0);
	attributes->AddChild("ColourMul", SeDataType(16, 0, 0x7FFFFFFF), &m_colourMul, 1, -1, -1, 0);
	SeAttribute* const child3 = attributes->AddChild("DrawOrderOffset", SeDataType(0x10006, 0, 0x7FFFFFFF), &m_flags, 4, 0, -1, 0);
	child3->m_type.m_iMin = -4;
	child3->m_type.m_iMax = 4;
	attributes->AddChild("FlagsBitfield", SeDataType(0x20005, 0, 0x7FFFFFFF), &m_flags, 1, -1, -1, 0);
}

void SeAttribute::AddPickerType(const SlStringT<char>& type)
{
	m_enumNames.Add(SeAttributeEnumName(type));
}

void SeDefinitionParticleReferenceNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	SeAttribute* const child1 = attributes->AddChild("ReferenceSystem", SeDataType(0x10016, 0, 0x7FFFFFFF), &m_referenceSystem, 1, -1, -1, 0);
	child1->AddPickerType(SeInstanceParticleSystemNode::m_SE_RTTI.m_pName);
	attributes->AddChild("ReferenceSystemName", SeDataType(0x2000B, 0, 0x7FFFFFFF), &m_referenceSystemName, 1, -1, -1, 0);
	attributes->AddChild("ReferenceSystemUID", SeDataType(0x8050005, 0, 0x7FFFFFFF), &m_hash, 1, -1, -1, 0);
}

SE_RTTI* SeInstanceParticleReferenceNode::GetSE_RTTI() const  // 0x00516610
{
	return &SeInstanceParticleReferenceNode::m_SE_RTTI;
}

SE_RTTI* SeInstanceParticleReferenceNode::GetSE_RTTIPtr() const
{
	return &SeInstanceParticleReferenceNode::m_SE_RTTI;
}

SeManagerBase* SeInstanceParticleReferenceNode::GetManager() const  // 0x00516620
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeInstanceParticleReferenceNode::GetManagerListVisible()  // 0x00516640
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeInstanceParticleReferenceNode::GetMetaFileSerialise() const  // 0x00516650
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeInstanceParticleReferenceNode::SetMetaFileSerialise(unsigned int serialise)  // 0x00516660
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// the name string and the system pointer are cleared by their own constructors
SeDefinitionParticleReferenceNode::SeDefinitionParticleReferenceNode()
{
	m_hash = 0;
	m_unknownFC = 0xADADADAD;
}

SE_RTTI* SeDefinitionParticleReferenceNode::GetSE_RTTI() const  // 0x00516B50
{
	return &SeDefinitionParticleReferenceNode::m_SE_RTTI;
}

SE_RTTI* SeDefinitionParticleReferenceNode::GetSE_RTTIPtr() const
{
	return &SeDefinitionParticleReferenceNode::m_SE_RTTI;
}

SeManagerBase* SeDefinitionParticleReferenceNode::GetManager() const  // 0x00516B60
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeDefinitionParticleReferenceNode::GetManagerListVisible()  // 0x00516B80
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDefinitionParticleReferenceNode::GetMetaFileSerialise() const  // 0x00516B90
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDefinitionParticleReferenceNode::SetMetaFileSerialise(unsigned int serialise)  // 0x00516BA0
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}
