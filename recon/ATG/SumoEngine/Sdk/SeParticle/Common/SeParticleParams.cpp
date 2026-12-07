#include "SeCore/Common/SeRTTI.h"
#include "SeParticle/Common/SeParticleParams.h"
#include "SeInstanceParticleParamsNode.h"
#include "SeParticleManager.h"

// The two creation functions for the instance node (cdecl, defined elsewhere). Both allocate a 0x90-byte
// SeInstanceParticleParamsNode, name it and attach it to the
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeCore/Common/SeNodeBase.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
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
	SeParticleManager::ms_pSE_RTTI_SINGLETON->m_paramsFlag =
		m_flags & 1;
}

// Creates the instance node for this definition, under the given name or else under the
// definition's own name, and fills it in from the definition.
SePtr<SeInstanceNode > SeDefinitionParticleParamsNode::Instance(const char* name, SeInstanceNode* parent,
	unsigned int flags)
{
	SePtr<SeInstanceParticleParamsNode > instance;
	if (name != 0)
	{
		instance = SeCreateNode<SeInstanceParticleParamsNode>(this, name);
	}
	else
	{
		instance = SeCreateNode<SeInstanceParticleParamsNode>(this, GetName(), m_uid);
	}
	// A direct call to SeDefinitionNode::InstanceDataAndHeirarchy. The generated SeDefinitionNode
	// header declares no virtuals, so the call is qualified with this class, which has that same inherited function.
	SeDefinitionParticleParamsNode::InstanceDataAndHeirarchy(instance, parent, flags);
	// The local is released after the result has taken its own reference
	// (presumably a conversion from the SePtr of the derived node class).
	return SePtr<SeInstanceNode >(instance.Get());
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
