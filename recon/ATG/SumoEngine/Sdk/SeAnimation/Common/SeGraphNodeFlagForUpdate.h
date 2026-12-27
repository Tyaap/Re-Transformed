#pragma once
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeSceneGraph/Common/SeSceneGraphCache.h"

// the graph's dirty flag for a node's parent (the root's bit when it has none)
inline void SeGraphNode_FlagForUpdate(SeGraphNode* node)
{
	SeSceneGraphCache_v2::DirtyGraph(node->GetParent().Get());
}
