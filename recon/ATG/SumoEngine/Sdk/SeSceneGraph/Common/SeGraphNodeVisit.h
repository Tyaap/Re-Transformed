#pragma once
// Hand-written: the visitor SeGraphNode::VisitDecendantsThatDeriveFrom fills, the original's SeGraphNode::FindVisitor<Se_TPointerArray<T>>:
// it keeps the pointer array every node found is added to. The build has one copy of the search for every array type (they are
// all pointer arrays), so the array is typed as one of graph nodes here; the callers read their nodes back with a static_cast.
// Not verified against the running game.
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeTArray.h"

class SeGraphNode;

struct SeGraphNodeFindVisitor
{
	Se_TPointerArray<SeGraphNode >* m_pArray;   // +0x00 where the nodes found go
};
