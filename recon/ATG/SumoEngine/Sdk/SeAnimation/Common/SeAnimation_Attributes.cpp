#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeAnimationManager.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeAnimation/Common/SeAnimationStreamNode.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeAnimation/Common/SeAnimationNodes.h"

#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SlRender/Common/SlInterlocked.h"
#include "ATG/SumoLibraries/Sdk/SlSkeleton/Common/SlSkeletonAllocator.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SlCore/Common/SlDebug.h"

// The editor attribute tables of the classes above: each AddChild names a member, gives its data
// type (SeDataType: a type id in the low byte plus flags; 0x700 opens a group with no data) and,
// for flag words, the bit to edit (fifth argument, -1 for whole values). Generated from the
// disassembly by a script and compiled.
//
// Guessed: the meaning of the SeDataType ids and of the
// AddChild arguments other than name, type and data, AddEnumValue / AddPickerType (unnamed helpers
// named in the request files). Members are reached by offset (AttrAt).

class SeMenu;

SeAnimationManager* SeAnimationManager::ms_pSE_RTTI_SINGLETON;                           // 0x00E9A3D0 (read raw)

// a loaded animation stream initialises itself
int SeInstanceAnimationStreamNode::OnCreatedObjectFromFile()
{
	Initialise();
	return 1;
}

void SeAnimationManager::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x004F1520
{
	m_SE_RTTI.m_pszCategory = "Animation";
}

void SeDefinitionAnimatorNode::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x004F1530
{
	m_SE_RTTI.m_pszCategory = "Animation";
	m_SE_RTTI.m_pszNamePrefix = "SE_ANIMATOR_";
}

void SeInstanceAnimatorNode::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x004F1550
{
	m_SE_RTTI.m_pszCategory = "Animation";
}

int SeInstanceAnimatorNode::OnCreatedObjectFromFile()
{
	CreateAnimator();
	InterlockedExchange(&m_animCompletion.m_state, 1);
	return 1;
}

void SeDefinitionAnimationStreamNode::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x004F1580
{
	m_SE_RTTI.m_pszCategory = "Animation";
	m_SE_RTTI.m_pszNamePrefix = "SE_ANIM_STREAM_";
}

// Once loaded, an animator definition finds its skeleton (an SlSkeleton named by the node's
// hash) and keeps it; an animation stream definition finds its animation (type hash 0x0A8F3129)
// and keeps it. A missing one is reported with the node's name.

int SeDefinitionAnimatorNode::OnCreatedObjectFromFile()
{
	const unsigned int uid = m_uid;
	const SlResPtr<SlSkeleton> skeleton = SlResourceDatabase::FindResourceByHash<SlSkeleton>(uid, SlStringIdHash<11>::Calc("SlSkeleton", kFnvOffsetBasis) >> 4, 1);
	if (skeleton.Get() != 0)
	{
		m_pSkeleton = SlResPtr<SlSkeleton>(skeleton);
	}
	else
	{
		SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\SeAnimation_Attributes.cpp", 0x37);
		SlDebugPrintf(SlDebugLevel_Error, "Error did not find skeleton for SeDefinitionAnimatorNode %s", GetName());
	}
	return 1;
}

int SeDefinitionAnimationStreamNode::OnCreatedObjectFromFile()
{
	const SlResPtr<SlAnimation> animation = SlResourceDatabase::FindResourceByHash<SlAnimation>(m_uid, 0x0A8F3129, 1);
	if (animation.Get() != 0)
	{
		m_animation = SlResPtr<SlAnimation>(animation);
	}
	else
	{
		SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\SeAnimation_Attributes.cpp", 0x71);
		SlDebugPrintf(SlDebugLevel_Error, "Error did not find anim for SeDefinitionAnimationStreamNode %s", GetName());
	}
	return 1;
}

void SeInstanceAnimationStreamNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszCategory = "Animation";
	SeAttribute* const child1 = attributes->AddChild("Playing", SeDataType(0x10505, 0, 0x7FFFFFFF), &m_playing, 1, -1, -1, 0);
	child1->AddEnumValue("NotPlaying", 0);
	child1->AddEnumValue("Forward", 1);
	child1->AddEnumValue("Reverse", 2);
	attributes->AddChild("PlayLooped", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_playLooped, 1, -1, -1, 0);
	attributes->AddChild("AutoPlay", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_autoPlay, 1, -1, -1, 0);
	attributes->AddChild("LoopCount", SeDataType(0x10005, 0, 0x7FFFFFFF), &m_loopCount, 1, -1, -1, 0);
	SeAttribute* const child5 = attributes->AddChild("StreamWeight", SeDataType(2055, 0, 0x7FFFFFFF), &m_weight, 1, -1, -1, 0);
	child5->m_type.m_fMin = 0.0f;
	child5->m_type.m_fMax = 1.0f;
	SeAttribute* const child6 = attributes->AddChild("BlendTranslateMode", SeDataType(1285, 0, 0x7FFFFFFF), &m_blendTranslateMode, 1, -1, -1, 0);
	child6->AddEnumValue("Normal", 0);
	child6->AddEnumValue("Additive", 1);
	child6->AddEnumValue("Subtractive", 2);
	SeAttribute* const child7 = attributes->AddChild("BlendRotateMode", SeDataType(1285, 0, 0x7FFFFFFF), &m_blendRotateMode, 1, -1, -1, 0);
	child7->AddEnumValue("Normal", 0);
	child7->AddEnumValue("Additive", 1);
	child7->AddEnumValue("Subtractive", 2);
	SeAttribute* const child8 = attributes->AddChild("BlendScaleMode", SeDataType(1285, 0, 0x7FFFFFFF), &m_blendScaleMode, 1, -1, -1, 0);
	child8->AddEnumValue("Normal", 0);
	child8->AddEnumValue("Additive", 1);
	child8->AddEnumValue("Subtractive", 2);
	attributes->AddChild("Duration", SeDataType(0x50007, 0, 0x7FFFFFFF), &m_duration, 1, -1, -1, 0);
}

SE_RTTI* SeAnimationManager::GetSE_RTTI() const  // 0x004F3B10
{
	return &SeAnimationManager::m_SE_RTTI;
}

SE_RTTI* SeAnimationManager::GetSE_RTTIPtr() const
{
	return &SeAnimationManager::m_SE_RTTI;
}

SeManagerBase* SeAnimationManager::GetManager() const  // 0x004F3B20
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeAnimationManager::GetManagerListVisible()  // 0x004F3B40
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeAnimationManager::GetMetaFileSerialise() const  // 0x004F3B50
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeAnimationManager::SetMetaFileSerialise(unsigned int serialise)  // 0x004F3B60
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}
