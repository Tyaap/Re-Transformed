#pragma once
// A header inline, used by SeGraphNode::InsertAfter / AddChildTail, called by AddChildHead, RemoveFromGraph and the
// OnPostLoadResolve functions. The name is a guess.
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"

// the graph's dirty flag for a node's parent (the root's bit when it has none)
inline void SeGraphNode_FlagForUpdate(SeGraphNode* node)
{
	SeSceneGraphCache_v2::DirtyFlags& dirty = SeSceneGraphCache_v2::ms_tDirtyFlags;
	const SePtr<SeGraphNode >& parent = node->GetParent();
	if (parent.Get() == 0)
	{
		dirty.m_tGraph.SetBit(0);
	}
	else
	{
		const unsigned int bit = parent->m_cacheIndex;
		if (bit != 0)
		{
			dirty.m_tGraph.SetBit(bit);
		}
	}
	dirty.m_uFlags |= 1;
}
