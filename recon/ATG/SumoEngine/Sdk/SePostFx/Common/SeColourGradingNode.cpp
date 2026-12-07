#include "SePostFx/Common/SeColourGradingNode_Attributes.h"
#include "SePostFx/Common/SeColourGradingNode.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"

#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include <new>
// Run-time type records (SE_RTTI): the class name, parent record, class id, manager slot, size and
// the four callbacks of SeRttiTemplates.h.
#include "SeCore/Common/SeRTTI.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SePostFxManager.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"

SePtr<SeInstanceNode > SeColourGradingDefinitionNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceNode > instance;
	if (name != 0)
	{
		instance = SeCreateNode<SeColourGradingInstanceNode>(this, name);
	}
	else
	{
		const char* ownName = GetName();
		instance = SeCreateNode<SeColourGradingInstanceNode>(this, ownName, m_uid);
	}
	SeColourGradingDefinitionNode::InstanceDataAndHeirarchy(instance, parent, flags);
	return SePtr<SeInstanceNode >(instance.Get());
}

// 0x00568C50 (folded on PC with the other empty SeInstanceNode-derived destructors: the class has nothing
// of its own to free)
SeColourGradingInstanceNode::~SeColourGradingInstanceNode()
{
}
