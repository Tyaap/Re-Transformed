#include "SeUtils/Common/SeTimeLineFlowControlEvents.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"

#include "SeCore/Common/SePtr.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "SeCore/Common/SeRTTI.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

#include "SeTimeLineManager.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeUtils/Common/SeTimeLineNodes.h"
#include "SeDefinitionTimelineNode.h"

// Run-time type records (SE_RTTI): the class name, parent record, class id, manager slot, size and
// the four callbacks of SeRttiTemplates.h.

namespace
{
	const unsigned int kLoopForEver = 0xFFFFFFFF;
}

SeInstanceTimeLineFlowControlEvent::SeInstanceTimeLineFlowControlEvent()
{
	m_loops = 0;
}

int SeInstanceTimeLineFlowControlEvent::OnReset()
{
	m_loops = 0;
	SeInstanceTimeLineEventNodeBase::OnReset();
	return 1;
}

// A timeline made from the definition; flag 1 tells whether it sits under an animation stream.

SE_RTTI* SeDefinitionTimeLineFlowControlEvent::GetSE_RTTI() const  // 0x00572EE0
{
	return &SeDefinitionTimeLineFlowControlEvent::m_SE_RTTI;
}

SE_RTTI* SeDefinitionTimeLineFlowControlEvent::GetSE_RTTIPtr() const
{
	return &SeDefinitionTimeLineFlowControlEvent::m_SE_RTTI;
}

SeManagerBase* SeDefinitionTimeLineFlowControlEvent::GetManager() const  // 0x00572EF0
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeDefinitionTimeLineFlowControlEvent::GetManagerListVisible()  // 0x00572F10
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDefinitionTimeLineFlowControlEvent::GetMetaFileSerialise() const  // 0x00572F20
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDefinitionTimeLineFlowControlEvent::SetMetaFileSerialise(unsigned int serialise)  // 0x00572F30
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SE_RTTI* SeInstanceTimeLineFlowControlEvent::GetSE_RTTI() const  // 0x00572F40
{
	return &SeInstanceTimeLineFlowControlEvent::m_SE_RTTI;
}

SE_RTTI* SeInstanceTimeLineFlowControlEvent::GetSE_RTTIPtr() const
{
	return &SeInstanceTimeLineFlowControlEvent::m_SE_RTTI;
}

SeManagerBase* SeInstanceTimeLineFlowControlEvent::GetManager() const  // 0x00572F50
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeInstanceTimeLineFlowControlEvent::GetManagerListVisible()  // 0x00572F70
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeInstanceTimeLineFlowControlEvent::GetMetaFileSerialise() const  // 0x00572F80
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeInstanceTimeLineFlowControlEvent::SetMetaFileSerialise(unsigned int serialise)  // 0x00572F90
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeDefinitionTimeLineFlowControlEvent::SeDefinitionTimeLineFlowControlEvent()
{
	m_autoLoopCountReset = 0;
	m_loopCount = 0;
}

// nothing of its own to undo: the bases and members clean up.
SeInstanceTimeLineFlowControlEvent::~SeInstanceTimeLineFlowControlEvent()
{
}

void SeInstanceTimeLineFlowControlEvent::OnUpdate()
{
	const SeDefinitionTimeLineFlowControlEvent* const definition = static_cast<const SeDefinitionTimeLineFlowControlEvent*>(m_pDefinition.Get());
	if ((m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) != 0 || definition == 0)
	{
		return;
	}
	SePtr<SeInstanceNode> timeline(static_cast<SeInstanceNode*>(SePtr<SeGraphNode>(GetParent().Get()).Get()));
	if (timeline.Get() == 0)
	{
		return;
	}
	const float now = timeline->GetTime();
	const SeInstanceTimeLineEventNodeBase* const event = static_cast<const SeInstanceTimeLineEventNodeBase*>(this);
	if (event->GetActivationTime() < now && now < event->GetActivationTime() + event->GetDurationTime() && m_fired == 0)
	{
		m_fired = 1;
	}
	const bool passed = now > event->GetDurationTime() + event->GetActivationTime() && m_fired == 1;
	if (!passed && !(now < event->GetActivationTime() && m_fired == 1))
	{
		return;
	}
	m_fired = 0;
	const unsigned int loopCount = definition->m_loopCount;
	if (m_loops < loopCount || loopCount == kLoopForEver)
	{
		++m_loops;
		if (GetParent().Get() != 0)
		{
			timeline->m_time = event->GetActivationTime();
		}
	}
	else if (definition->m_autoLoopCountReset != 0)
	{
		m_loops = 0;
	}
}

// A flow control event clears its node flag 0x2000 when it is made (the editor's copy of the
// flags follows, without 0x8), then is made as an instance node.
int SeInstanceTimeLineFlowControlEvent::OnCreate()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoUpdateCallback);
	return SeInstanceTimeLineEventNodeBase::OnCreate();
}

// an instance named after the request, or after the definition with its timestamp,
// then set up by the definition (InstanceDataAndHeirarchy)
SePtr<SeInstanceNode> SeDefinitionTimeLineFlowControlEvent::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceTimeLineFlowControlEvent> instance;
	if (name != 0)
	{
		instance = SeCreateNode<SeInstanceTimeLineFlowControlEvent>(this, name);
	}
	else
	{
		instance = SeCreateNode<SeInstanceTimeLineFlowControlEvent>(this, GetName(), m_uid);
	}
	InstanceDataAndHeirarchy(instance.Get(), parent, flags);
	return SePtr<SeInstanceNode>(instance.Get());
}
