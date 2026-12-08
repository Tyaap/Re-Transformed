#pragma once
// The visitor SeGraphNode::VisitDecendantsThatDeriveFrom fills: it keeps the pointer array every node found is added to.
// The array is typed as one of graph nodes here; the callers read their nodes back with a static_cast.
#include "SeCore/Common/SeTArray.h"

class SeGraphNode;

struct SeGraphNodeFindVisitor
{
	Se_TPointerArray<SeGraphNode>* m_pArray; // +0x00 where the nodes found go
};
