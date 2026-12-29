#include "SeCore/Common/SeRTTI.h"
#include "SeParticleParams.h"
#include "SeInstanceParticleParamsNode.h"
#include "SeParticleManager.h"

#include "SeCore/Common/SeCreateNode.h"
#include "SlMaths/Common/SlSimd.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"

class SeMenu;
// SeDefinitionParticleParamsNode

SeManagerBase* SeDefinitionParticleParamsNode::GetManager() const
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeDefinitionParticleParamsNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDefinitionParticleParamsNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDefinitionParticleParamsNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeDefinitionParticleParamsNode::~SeDefinitionParticleParamsNode()
{
}

// Hands this node's two parameters to the particle manager every update.
void SeInstanceParticleParamsNode::OnUpdate()
{
	SeParticleManager::ms_pSE_RTTI_SINGLETON->m_paramsScale =
		m_scale;
	SeParticleManager::ms_pSE_RTTI_SINGLETON->m_maxClipParticleDisabled =
		m_flags & kFlag_MaxClipParticleDisabled;
}

// Creates the instance node for this definition, under the given name or else under the
// definition's own name, and fills it in from the definition.
SePtr<SeInstanceNode> SeDefinitionParticleParamsNode::Instance(const char* name, SeInstanceNode* parent,
	unsigned int flags)
{
	SePtr<SeInstanceParticleParamsNode> instance;
	if (name != 0)
	{
		instance = SeCreateNode<SeInstanceParticleParamsNode>(this, name);
	}
	else
	{
		instance = SeCreateNode<SeInstanceParticleParamsNode>(this, GetName(), m_uid);
	}
	SeDefinitionParticleParamsNode::InstanceDataAndHeirarchy(instance, parent, flags);
	return SePtr<SeInstanceNode>(instance.Get());
}

// SeInstanceParticleParamsNode

SE_RTTI* SeInstanceParticleParamsNode::GetSE_RTTI() const
{
	return &SeInstanceParticleParamsNode::m_SE_RTTI;
}

SE_RTTI* SeInstanceParticleParamsNode::GetSE_RTTIPtr() const
{
	return &SeInstanceParticleParamsNode::m_SE_RTTI;
}

SeManagerBase* SeInstanceParticleParamsNode::GetManager() const
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeInstanceParticleParamsNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeInstanceParticleParamsNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeInstanceParticleParamsNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeInstanceParticleParamsNode::~SeInstanceParticleParamsNode()
{
}

SE_RTTI* SeDefinitionParticleParamsNode::GetSE_RTTI() const
{
	return &SeDefinitionParticleParamsNode::m_SE_RTTI;
}

SE_RTTI* SeDefinitionParticleParamsNode::GetSE_RTTIPtr() const
{
	return &SeDefinitionParticleParamsNode::m_SE_RTTI;
}

int SeInstanceParticleParamsNode::OnCreatedObjectFromFile()
{
	return 1;
}

void SeDefinitionParticleParamsNode::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
}

void SeInstanceParticleParamsNode::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
}

// 0x00687920 folded on PC with ScreenSplashSgNode::OnCreate
int SeInstanceParticleParamsNode::OnCreate()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoUpdateCallback);
	return SeInstanceNode::OnCreate();
}
