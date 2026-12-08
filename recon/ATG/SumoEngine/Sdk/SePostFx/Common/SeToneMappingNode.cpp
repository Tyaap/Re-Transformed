#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeToneMappingNode_Attributes.h"
#include "SeToneMappingNode.h"
#include "SeCore/Common/SeCreateNode.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SePostFxManager.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include <new>

SePtr<SeInstanceNode> SeToneMappingDefinitionNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceNode> instance;
	if (name != 0)
	{
		instance = SeCreateNode<SeToneMappingInstanceNode>(this, name);
	}
	else
	{
		const char* ownName = GetName();
		instance = SeCreateNode<SeToneMappingInstanceNode>(this, ownName, m_uid);
	}
	SeToneMappingDefinitionNode::InstanceDataAndHeirarchy(instance, parent, flags);
	return SePtr<SeInstanceNode>(instance.Get());
}

// The class has nothing of its own to free, so its destructor is empty.
SeToneMappingInstanceNode::~SeToneMappingInstanceNode()
{
}
