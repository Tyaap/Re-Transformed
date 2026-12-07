#include "SeSceneGraph/Common/SeTransform.h"
#include "SlMemory/Common/SlMemory.h"

#include "SeParticleManager.h"
#include "SlParticle/Common/SlParticleSystem.h"
#include "SeParticle/Common/SeParticleReference.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeCore/Common/SeNodeBase.h"

#include "SlSceneManager/Common/SlSceneEntity.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeParticle/Common/SeParticleSystem_Attributes.h"
#include "SeParticle/Common/SeParticleSystem.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

class SeMenu;

void SeDefinitionParticleSystemNode::SetMetaFileSerialise(unsigned int serialise)  // 0x00524450
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// a loaded particle system makes its system (unless node flag 0x2000000 says not, or there is no
// definition) and syncs its flags; a draw layer word (low 12 bits) still at the old default 1
// becomes 0x3F
int SeInstanceParticleSystemNode::OnCreatedObjectFromFile()
{
	if (GetDefinitionPtr() != 0)
	{
		CreateSystemInstance();
		SyncSystemFlags();
	}
	if ((m_layer & 0xFFF) == 1)
	{
		m_layer = (m_layer & 0xFFFFF03F) | 0x3F;
	}
	return 1;
}
// The editor attribute tables of the classes above: each AddChild names a member, gives its data
// type (SeDataType: a type id in the low byte plus flags; 0x700 opens a group with no data) and,
// for flag words, the bit to edit (fifth argument, -1 for whole values). Generated from the
// disassembly by a script and compiled.
//
// Guessed: the meaning of the SeDataType ids and of the
// AddChild arguments other than name, type and data, AddEnumValue / AddPickerType (unnamed helpers
// named in the request files).

void SeDefinitionParticleSystemNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_metaFileSerialise = 1;
	attributes->AddChild("SystemFlagsBitField", SeDataType(0x20005, 0, 0x7FFFFFFF), &m_flags, 1, -1, -1, 0);
	attributes->AddChild("WorldSpace", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_flags, 1, 0, -1, 0);
	attributes->AddChild("MaxClipSize", SeDataType(7, 0, 0x7FFFFFFF), &m_maxClipSize, 1, -1, -1, 0);
	attributes->AddChild("MaxClipSizeDisabled", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_flags, 1, 1, -1, 0);
	attributes->AddChild("ForceOpaquePass", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_flags, 1, 6, -1, 0);
	SeAttribute* const child6 = attributes->AddChild("DrawOrder", SeDataType(0x10006, 0, 0x7FFFFFFF), &m_flags, 4, 2, -1, 0);
	child6->m_type.m_iMin = -4;
	child6->m_type.m_iMax = 4;
}

void SeInstanceParticleSystemNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	attributes->AddChild("Colour_Add", SeDataType(16, 0, 0x7FFFFFFF), &m_colourAdd, 1, -1, -1, 0);
	attributes->AddChild("Colour_Mul", SeDataType(16, 0, 0x7FFFFFFF), &m_colourMul, 1, -1, -1, 0);
	attributes->AddChild("RenderGroup0", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_layer, 1, 0, -1, 0);
	attributes->AddChild("RenderGroup1", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_layer, 1, 1, -1, 0);
	attributes->AddChild("RenderGroup2", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_layer, 1, 2, -1, 0);
	attributes->AddChild("RenderGroup3", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_layer, 1, 3, -1, 0);
	SeAttribute* const child7 = attributes->AddChild("DrawOrderOverride", SeDataType(0x10006, 0, 0x7FFFFFFF), &m_layer, 4, 12, -1, 0);
	child7->m_type.m_iMin = -4;
	child7->m_type.m_iMax = 4;
	attributes->AddChild("SystemFlags", SeDataType(0x20005, 0, 0x7FFFFFFF), &m_layer, 1, -1, -1, 0);
}

SE_RTTI* SeDefinitionParticleSystemNode::GetSE_RTTI() const  // 0x00524DA0
{
	return &SeDefinitionParticleSystemNode::m_SE_RTTI;
}

SE_RTTI* SeDefinitionParticleSystemNode::GetSE_RTTIPtr() const
{
	return &SeDefinitionParticleSystemNode::m_SE_RTTI;
}

SeManagerBase* SeDefinitionParticleSystemNode::GetManager() const  // 0x00524DB0
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeDefinitionParticleSystemNode::GetManagerListVisible()  // 0x00524DD0
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDefinitionParticleSystemNode::GetMetaFileSerialise() const  // 0x00524DE0
{
	return m_SE_RTTI.m_metaFileSerialise;
}

SE_RTTI* SeInstanceParticleSystemNode::GetSE_RTTI() const  // 0x00526270
{
	return &SeInstanceParticleSystemNode::m_SE_RTTI;
}

SE_RTTI* SeInstanceParticleSystemNode::GetSE_RTTIPtr() const
{
	return &SeInstanceParticleSystemNode::m_SE_RTTI;
}

SeManagerBase* SeInstanceParticleSystemNode::GetManager() const  // 0x00526280
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeInstanceParticleSystemNode::GetManagerListVisible()  // 0x005262A0
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeInstanceParticleSystemNode::GetMetaFileSerialise() const  // 0x005262B0
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeInstanceParticleSystemNode::SetMetaFileSerialise(unsigned int serialise)  // 0x005262C0
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

void SeInstanceParticleSystemNode::OnTrigger()
{
	SlInstanceParticleSystem* const system = m_pSystem;
	if (system != 0)
	{
		system->Trigger();
	}
}

SlSceneRef<SlSceneObject > SeInstanceParticleSystemNode::GetSlSceneObject()
{
	return m_sceneTask;
}

// 0x0065AC90 folded on PC with SurfaceWaveSwapInstanceNode::OnCreatedObjectFromFile
int SeDefinitionParticleSystemNode::OnCreatedObjectFromFile()
{
	OnCreate();
	return 1;
}
