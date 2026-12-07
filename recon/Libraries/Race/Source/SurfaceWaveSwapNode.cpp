#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeCore/Common/SePtrBase.h"

#include "Libraries/Race/Source/SurfaceWaveSwapNode.h"

#include "Libraries/Water/Common/Water13Node.h"
#include "Libraries/Water/Common/Water13SplashDefinitions.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "Libraries/Water/Common/WaterManager.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeCore/Common/SeNodeBase.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"

// The run-time class information accessors of the node classes above: GetManager returns the manager
// the class' SE_RTTI block points at (when set), GetManagerListVisible and
// Get/SetMetaFileSerialise read or write words of the block and GetSE_RTTI returns
// the block itself. The blocks are statics; each is declared extern below.
// The g_<Class>_RTTI names are descriptive.

class SeMenu;

// the definition node's constructor: SeDefinitionNode's, then this class's vtable
SurfaceWaveSwapDefinitionNode::SurfaceWaveSwapDefinitionNode()
{
}

SE_RTTI* SurfaceWaveSwapDefinitionNode::GetSE_RTTI() const
{
	return &SurfaceWaveSwapDefinitionNode::m_SE_RTTI;
}

SE_RTTI* SurfaceWaveSwapDefinitionNode::GetSE_RTTIPtr() const
{
	return &SurfaceWaveSwapDefinitionNode::m_SE_RTTI;
}

void SurfaceWaveSwapDefinitionNode::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
}

int SurfaceWaveSwapDefinitionNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SurfaceWaveSwapDefinitionNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SurfaceWaveSwapDefinitionNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

int SurfaceWaveSwapInstanceNode::OnCreatedObjectFromFile()
{
	OnCreate();
	return 1;
}

SeManagerBase* SurfaceWaveSwapDefinitionNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

SurfaceWaveSwapDefinitionNode::~SurfaceWaveSwapDefinitionNode()
{
}

// Scheduled for deletion: both linked nodes let go, then the instance node's own handling.
int SurfaceWaveSwapInstanceNode::OnScheduledForDeletion()
{
	m_waterInstance = 0;
	m_surfaceWaves = 0;
	return SeInstanceNode::OnScheduledForDeletion();
}

void SurfaceWaveSwapInstanceNode::OnUpdate()
{
	Water13InstanceNode* const water = static_cast<Water13InstanceNode*>(m_waterInstance.Get());
	if (water != 0)
	{
		const SeNodeBase* const definition = water->GetDefinition();
		if (definition != 0 && m_surfaceWaves.Get() != 0)
		{
			water->BlendToWaves(static_cast<Water13SurfaceWavesDefNode*>(m_surfaceWaves.Get())->m_waves, m_fBlendTime);
		}
	}
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
}

SurfaceWaveSwapInstanceNode::SurfaceWaveSwapInstanceNode()
{
	m_fBlendTime = 2.0f;
	m_uiWaterInstanceUid = 0;
	m_uiWaveDefinitionUid = 0;
	m_unknown9C = 0;
}

SE_RTTI* SurfaceWaveSwapInstanceNode::GetSE_RTTI() const
{
	return &SurfaceWaveSwapInstanceNode::m_SE_RTTI;
}

SE_RTTI* SurfaceWaveSwapInstanceNode::GetSE_RTTIPtr() const
{
	return &SurfaceWaveSwapInstanceNode::m_SE_RTTI;
}

int SurfaceWaveSwapInstanceNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SurfaceWaveSwapInstanceNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SurfaceWaveSwapInstanceNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeManagerBase* SurfaceWaveSwapInstanceNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

SurfaceWaveSwapInstanceNode::~SurfaceWaveSwapInstanceNode()
{
}

int SurfaceWaveSwapInstanceNode::OnPostLoadResolve()
{
	if (m_waterInstance.Get() == 0)
	{
		m_waterInstance = SePtr<SeNodeBase >(WaterManager::ms_pSE_RTTI_SINGLETON->FindInstance(m_uiWaterInstanceUid));
	}
	if (m_surfaceWaves.Get() == 0)
	{
		m_surfaceWaves = SePtr<SeNodeBase >(WaterManager::ms_pSE_RTTI_SINGLETON->FindDefinition(m_uiWaveDefinitionUid));
	}
	return m_waterInstance.Get() != 0 && m_surfaceWaves.Get() != 0;
}

// creates the instance node under the given name, or else under the definition's own name ("NoName"
// when it has none) with its uid, and fills it in from the definition
SePtr<SeInstanceNode > SurfaceWaveSwapDefinitionNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceNode > instance;
	if (name != 0)
	{
		instance = static_cast<SeInstanceNode*>(SeCreateNode<SurfaceWaveSwapInstanceNode>(this, name));
	}
	else
	{
		const char* ownName = GetName();
		instance = static_cast<SeInstanceNode*>(SeCreateNode<SurfaceWaveSwapInstanceNode>(this, ownName,
			m_uid));
	}
	InstanceDataAndHeirarchy(instance, parent, flags);      // through the vtable (slot 75)
	return SePtr<SeInstanceNode >(instance.Get());
}

void SurfaceWaveSwapInstanceNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	SeAttribute* const child1 = attributes->AddChild("WaterInstance", SeDataType(0x10016, 0, 0x7FFFFFFF), &m_waterInstance, 1, -1, -1, 0);
	child1->AddPickerType(Water13InstanceNode::m_SE_RTTI.m_pName);
	SeAttribute* const child2 = attributes->AddChild("SurfaceWaves", SeDataType(0x10016, 0, 0x7FFFFFFF), &m_surfaceWaves, 1, -1, -1, 0);
	child2->AddPickerType(Water13SurfaceWavesDefNode::m_SE_RTTI.m_pName);
	{
		SeAttribute* const child = attributes->AddChild("Blend_Time", SeDataType(7, 0, 0x7FFFFFFF), &m_fBlendTime, 1, -1, -1, 0);
		child->m_type.m_fStep = 0.1f;
		child->m_type.m_fScale = 1.0f;
		child->m_type.m_fMin = 0.0f;
		child->m_type.m_fMax = 1000.0f;
	}
	attributes->AddChild("m_uiWaterInstanceUid", SeDataType(0x8040005, 0, 0x7FFFFFFF), &m_uiWaterInstanceUid, 1, -1, -1, 0);
	attributes->AddChild("m_uiWaveDefinitionUid", SeDataType(0x8040005, 0, 0x7FFFFFFF), &m_uiWaveDefinitionUid, 1, -1, -1, 0);
}
