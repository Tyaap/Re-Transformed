// The run-time class information accessors of the node classes above: GetManager returns the manager
// the class' SE_RTTI block points at (when set), GetManagerListVisible and
// Get/SetMetaFileSerialise read or write words of the block and GetSE_RTTI returns
// the block itself. The blocks are statics; each is declared extern below.
// The g_<Class>_RTTI names are descriptive.
#include "SeCore/Common/SeRTTI.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "Libraries/Race/Source/TrackRenderNode.h"

#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeRender/Common/SeEntity.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeManagerBase.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomManager.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class SeMenu;

TrackRenderDefinitionNode::TrackRenderDefinitionNode()
{
}

SE_RTTI* TrackRenderDefinitionNode::GetSE_RTTI() const
{
	return &TrackRenderDefinitionNode::m_SE_RTTI;
}

SE_RTTI* TrackRenderDefinitionNode::GetSE_RTTIPtr() const
{
	return &TrackRenderDefinitionNode::m_SE_RTTI;
}

int TrackRenderDefinitionNode::OnCreatedObjectFromFile()
{
	return 1;
}

int TrackRenderInstanceNode::OnCreatedObjectFromFile()
{
	return 1;
}

void TrackRenderInstanceNode::OnUpdate()
{
}

void TrackRenderDefinitionNode::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
}

void TrackRenderInstanceNode::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
}

// OnCreate only defers to the base's "return 1" body, shared with the other nodes that do the same.
int TrackRenderInstanceNode::OnCreate()
{
	return SeInstanceEntityNode::OnCreate();
}

int TrackRenderDefinitionNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int TrackRenderDefinitionNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void TrackRenderDefinitionNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeManagerBase* TrackRenderDefinitionNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

TrackRenderDefinitionNode::~TrackRenderDefinitionNode()
{
}

SE_RTTI* TrackRenderInstanceNode::GetSE_RTTI() const
{
	return &TrackRenderInstanceNode::m_SE_RTTI;
}

SE_RTTI* TrackRenderInstanceNode::GetSE_RTTIPtr() const
{
	return &TrackRenderInstanceNode::m_SE_RTTI;
}

int TrackRenderInstanceNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int TrackRenderInstanceNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void TrackRenderInstanceNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeManagerBase* TrackRenderInstanceNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

TrackRenderInstanceNode::TrackRenderInstanceNode()
{
}

// the entity part's destructor, inlined: the scene object is let go (a counted reference)
TrackRenderInstanceNode::~TrackRenderInstanceNode()
{
}

SePtr<SeInstanceNode > TrackRenderDefinitionNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceNode > instance;
	if (name != 0)
	{
		instance = SeCreateNode<TrackRenderInstanceNode>(this, name);
	}
	else
	{
		const char* ownName = GetName();
		instance = SeCreateNode<TrackRenderInstanceNode>(this, ownName, m_uid);
	}
	InstanceDataAndHeirarchy(instance, parent, flags);      // through the vtable (slot 75)
	static_cast<SeDefinitionTransformNode*>(this)->InstanceData(static_cast<SeInstanceTransformNode*>(instance.Get()));
	return SePtr<SeInstanceNode >(instance.Get());
}
