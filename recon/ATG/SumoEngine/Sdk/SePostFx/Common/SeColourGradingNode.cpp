#include "SeColourGradingNode_Attributes.h"
#include "SeColourGradingNode.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeCore/Common/SeCreateNode.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SePostFxManager.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include <new>

SePtr<SeInstanceNode> SeColourGradingDefinitionNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceNode> instance;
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
	return SePtr<SeInstanceNode>(instance.Get());
}

// 0x00568C50 (the class has nothing of its own to free)
SeColourGradingInstanceNode::~SeColourGradingInstanceNode()
{
}
