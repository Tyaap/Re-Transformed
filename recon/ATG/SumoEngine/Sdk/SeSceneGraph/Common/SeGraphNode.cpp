#include "SeGraphNode.h"
#include "SeInstanceNode.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SePtrBase.h"

#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlSceneRef.h"
#include "SeGraphNodeRenderMask.h"
#include "SlSceneManager/Common/SlSceneEntity.h"
#include "SeCore/Common/SePtr.h"
#include "SlCore/Common/SlStringT.h"
#include "SeAnimation/Common/SeGraphNodeFlagForUpdate.h"
#include "SlRender/Common/SlRenderer.h"
#include "SeCore/Common/SeApp.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "SeCore/Common/SeMessageManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeManagerBase.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeManagedNode.h"

// A graph node keeps its parent and, as its initial state, the parent and the node flags (the edit copy without
// flag 8). Committing the current state copies them and commits the transform; resetting restores the flags
// 0x27F from the edit copy.
// The links are node references (SePtr): the parent, the first child, the previous sibling (the first child's
// is the last child: a ring), the next sibling, the parent kept as the initial state. A node with flag 0x01000000
// has no parent yet (its parent word holds the name to resolve), so it is read as ms_EmptyParent. One class
// mutex guards the links.

namespace
{
	const unsigned int kResetFlags = SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate | SeNodeBaseFlag_EnableRenderDebug | SeNodeBaseFlag_DisableThisRender | SeNodeBaseFlag_DisableThisUpdate | SeNodeBaseFlag_DisableThisRenderDebug | SeNodeBaseFlag_Paused;
}
// two more node pointers that stay empty: the first is only destroyed at exit, nothing reads it (descriptive
// name); the second is what an instance whose definition is not resolved yet (flag 0x02000000) reads as its
// definition: a plain definition pointer (m_pDefinition).
static SePtr<SeNodeBase > s_emptyNodeRef;                             // 0x00BC42A0
SeWeakPtr<SeDefinitionNode > SeInstanceNode::ms_pNullDefinition;                     // 0x00BC42A8

// attribute names the file keeps but nothing reads (only constructed and destroyed)
SlStringT<char> g_DirtyName("Dirty");                                 // 0x00BC42D0
SlStringT<char> g_EditStateName("EditState");                             // 0x00BC42F0
SlStringT<char> g_SaveableName("Saveable");                              // 0x00BC42B0

// The class mutex and the parent of a node whose parent is
// not resolved yet (always empty).
SlMutex SeGraphNode::m_ClassMutex;                                       // 0x00BC4270
SePtr<SeGraphNode > SeGraphNode::ms_EmptyParent;

void SeGraphNode::OnDelete()
{
	ResetUnResolvedParent();
	SeNodeBase::OnDelete();
}

// the per-node calls a subtree walk makes when a subtree joins or leaves the graph. SeGraphNode::SignalDirty: a header inline
// (SeGraphNode.h); its copy here is the member pointer's (SeGraphNode::TraverseDepthFirst).

void SeGraphNode::SignalAddedToGraph()
{
	OnAddedToGraphInternal();
}

void SeGraphNode::SignalRemovedFromGraph()
{
	OnRemovedFromGraphInternal();
}

// The scene graph's own commands: commit or reset the node. A reset is ignored in edit mode.
void SeGraphNode::OnMessage(SeMessageBase* message)
{
	if (message->m_kind == SeMessageKind_Node && message->m_pCallback == 0)
	{
		switch (message->m_id)
		{
		case SeMessageId_CommitBaseFlags:
			m_editFlags = m_nodeFlags & ~SeNodeBaseFlag_EnableRenderDebug;
			SeNodeBase::OnMessage(message);
			return;
		case SeMessageId_CommitTransform:
			OnCommitCurrentTransformToInitialState();
			break;
		case SeMessageId_CommitFullState:
			OnCommitCurrentStateToInitialState();
			SeNodeBase::OnMessage(message);
			return;
		case SeMessageId_Connect:
			if ((SeApp::ms_pSingleton->m_appFlags & 4) != 0)
			{
				SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\SeGraphNode.cpp", 0x1A6);
				SlDebugPrintf(SlDebugLevel_Error, "Attempt to reset an Sg Node while in Edit mode Ignored!!");
				return;
			}
			break;
		}
	}
	SeNodeBase::OnMessage(message);
}

// TraverseUpdateWorldTransforms: a node that is active and visible (flags 1 and 4) and not frozen (flag 0x20
// clear) updates its own transform when it has one (flag 0x20000000) and its first child with its children (a
// call with true); with children set the siblings update on their own (a call with false).
void SeGraphNode::TraverseUpdateWorldTransforms(bool siblings)
{
	const unsigned int flags = m_nodeFlags;
	if ((((~flags & SeNodeBaseFlag_DisableThisUpdate) | (flags & (SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableUpdate))) ^ (SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableUpdate | SeNodeBaseFlag_DisableThisUpdate)) == 0)   // xor form (0x00566D34)
	{
		if ((flags & SeNodeBaseFlag_Transform) != 0)
		{
			static_cast<SeInstanceTransformNode*>(this)->OnUpdateWorldTransform();
		}
		if (m_pFirstChild != 0)
		{
			m_pFirstChild->TraverseUpdateWorldTransforms(true);
		}
	}
	if (siblings)
	{
		for (SeGraphNode* node = m_pNextSibling; node != 0; node = node->m_pNextSibling)
		{
			node->TraverseUpdateWorldTransforms(false);
		}
	}
}

void SeGraphNode::TraverseDepthFirst(SeGraphNode* node, void(SeGraphNode::* visit)())
{
	(node->*visit)();
	SeGraphNode* const child = node->m_pFirstChild;
	if (child != 0)
	{
		TraverseDepthFirst(child, visit);
	}
	SeGraphNode* const sibling = node->m_pNextSibling;
	if (sibling != 0)
	{
		TraverseDepthFirst(sibling, visit);
	}
}

int SeGraphNode::OnCommitCurrentStateToInitialState()
{
	m_pInitialParent = m_pParent;
	m_editFlags = m_nodeFlags & ~SeNodeBaseFlag_EnableRenderDebug;
	OnCommitCurrentTransformToInitialState();
	return 1;
}

// A plain graph node has no scene object (the base answer: an empty reference). Walking a subtree depth first
// calls the member on each node, then walks its children (the first child, then the next sibling).
SlSceneRef<SlSceneObject > SeGraphNode::GetSlSceneObject()
{
	return SlSceneRef<SlSceneObject >();
}

int SeGraphNodeRenderMaskVisitor::Visit(SeGraphNode* node)
{
	SlSceneRef<SlSceneObject > object = node->GetSlSceneObject();
	if (object.Get() != 0)
	{
		const unsigned int mask = (object->m_drawFlags | (m_set & object->m_windowMask)) & ~(m_clear & object->m_windowMask);
		object->SetDrawFlags(mask);
		if (object->m_layerMask != 0 && object->m_layerMask != mask)
		{
			object->m_layerMask = mask;
		}
	}
	return 1;
}

void SeGraphNode_ModifyRenderMaskTask(SlRenderContext&, SeGraphNodeRenderMaskVisitor* visitor)
{
	visitor->Visit(visitor->m_pRoot);
}

// The node's scene object goes on or off the render thread's side through a queued task, which
// takes a reference along and lets it go when it has run. On the PC the two task bodies are folded with
// Water's identical ones (0x00460C10 / 0x00460C70).
struct ActivateDeactivateRenderData
{
	static void OnActivateRender(SlRenderContext&, void* data)
	{
		SlSceneEntity* const entity = static_cast<SlSceneEntity*>(data);
		entity->SetLayerMask(entity->m_drawFlags);
		SlSceneRef<SlSceneEntity>::Release(entity);
	}

	static void OnDeactivateRender(SlRenderContext&, void* data)
	{
		SlSceneEntity* const entity = static_cast<SlSceneEntity*>(data);
		entity->SetLayerMask(0);
		SlSceneRef<SlSceneEntity>::Release(entity);
	}
};

void SeGraphNode::OnActivateRender()
{
	SlSceneRef<SlSceneObject> object = GetSlSceneObject();
	if (object.Get() != 0)
	{
		SlSceneRef<SlSceneObject>::AddRef(object.Get());
		SlRenderer::QueueFunctionTask(&ActivateDeactivateRenderData::OnActivateRender, object.Get(), 0);
	}
}

void SeGraphNode::OnDeactivateRender()
{
	SlSceneRef<SlSceneObject> object = GetSlSceneObject();
	if (object.Get() != 0)
	{
		SlSceneRef<SlSceneObject>::AddRef(object.Get());
		SlRenderer::QueueFunctionTask(&ActivateDeactivateRenderData::OnDeactivateRender, object.Get(), 0);
	}
}

int SeGraphNode::Traverse(SeGraphNodeRenderMaskVisitor& visitor, bool siblings)
{
	if (!visitor.Visit(this))
	{
		return 0;
	}
	if (m_pFirstChild != 0 && !m_pFirstChild->Traverse(visitor, true))
	{
		return 0;
	}
	if (siblings)
	{
		for (SeGraphNode* node = m_pNextSibling; node != 0; node = node->m_pNextSibling)
		{
			if (!node->Traverse(visitor, false))
			{
				return 0;
			}
		}
	}
	return 1;
}

// the links start empty
SeGraphNode::SeGraphNode()
{
}

// Searches by type (the node's DerivesFrom): the first node from this one on (itself, then its next siblings,
// then its children) and the first descendant (from the first child on) as a new reference.
SeGraphNode* SeGraphNode::FindNodeThatDerivesFrom(const SE_RTTI& type)
{
	if (DerivesFrom(type) != 0)
	{
		return this;
	}
	SeGraphNode* found = 0;
	if (m_pNextSibling != 0)
	{
		found = m_pNextSibling->FindNodeThatDerivesFrom(type);
		if (found != 0)
		{
			return found;
		}
	}
	if (m_pFirstChild != 0)
	{
		found = m_pFirstChild->FindNodeThatDerivesFrom(type);
	}
	return found;
}

SePtr<SeGraphNode > SeGraphNode::FindFirstDecendantInternalThatDeriveFrom(const SE_RTTI& type)
{
	SeGraphNode* const child = m_pFirstChild;
	if (child != 0)
	{
		return SePtr<SeGraphNode >(child->FindNodeThatDerivesFrom(type));
	}
	return SePtr<SeGraphNode >();
}

SE_RTTI* SeGraphNode::GetSE_RTTI() const  // 0x005670E0
{
	return &SeGraphNode::m_SE_RTTI;
}

SE_RTTI* SeGraphNode::GetSE_RTTIPtr() const
{
	return &SeGraphNode::m_SE_RTTI;
}

SeManagerBase* SeGraphNode::GetManager() const  // 0x005670F0
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeGraphNode::GetManagerListVisible()  // 0x00567110
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeGraphNode::GetMetaFileSerialise() const  // 0x00567120
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeGraphNode::SetMetaFileSerialise(unsigned int serialise)  // 0x00567130
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// nothing to do for a plain graph node
void SeGraphNode::OnRemovedFromGraph()
{
}

void SeGraphNode::OnAddedToGraph()
{
}

// The graph node's destructor drops its links (four of them, and the parent, in that order: the members'
// destructors).
SeGraphNode::~SeGraphNode()
{
}

void SeGraphNode_ModifyRenderMaskRecursiveTask(SlRenderContext&, SeGraphNodeRenderMaskVisitor* visitor)
{
	SeGraphNode* const root = visitor->m_pRoot;
	if (visitor->Visit(root) && root->m_pFirstChild != 0)
	{
		root->m_pFirstChild->Traverse(*visitor, true);
	}
}

// ModifyRenderMask: the visitor (the node, the bits to set and to clear) goes to the render thread
// as the payload of a render command, which visits the node alone or, recursive, the node and
// its subtree.
void SeGraphNode::ModifyRenderMask(unsigned int set, unsigned int clear, unsigned int recursive)
{
	void (* const function)(SlRenderContext&, SeGraphNodeRenderMaskVisitor*) =
		recursive != 0 ? &SeGraphNode_ModifyRenderMaskRecursiveTask : &SeGraphNode_ModifyRenderMaskTask;
	SlRenderer::ms_tTaskMutex.Lock();
	SeGraphNodeRenderMaskCommand* const command = static_cast<SeGraphNodeRenderMaskCommand*>(SlRenderer::TaskQueueAlloc(sizeof(SeGraphNodeRenderMaskCommand)));
	SeGraphNodeRenderMaskVisitor* const payload = &command->m_payload;
	command->m_pCall = 0;
	command->m_pFunction = function;
	command->m_pPayload = payload;
	command->m_size = sizeof(SeGraphNodeRenderMaskCommand);
	payload->m_pRoot = this;
	payload->m_set = set;
	payload->m_clear = clear;
	RenderCommand_Submit(payload);
}

// GetLastChild: the children form a ring through their previous links, so the last child
// is the first child's previous one.

SePtr<SeGraphNode > SeGraphNode::GetLastChild()
{
	if (m_pFirstChild != 0)
	{
		return SePtr<SeGraphNode >(m_pFirstChild->m_pPrevSibling);
	}
	return SePtr<SeGraphNode >();
}

// A child without a parent goes first among the children: the old first child becomes its next
// sibling, the ring's last child its previous one (itself when it is the only child); it learns
// its parent, joins the graph (flag 0x8000, queued for an update, OnAddedToGraphInternal) and so
// does its subtree (dirty, then added).
void SeGraphNode::AddChildHead(const SePtr<SeGraphNode >& child)
{
	SlMutexLock lock(m_ClassMutex);
	if (child->GetParent().Get() == 0)
	{
		SeGraphNode* last = GetLastChild();
		if (m_pFirstChild.Get() != child.Get())
		{
			child->m_pNextSibling = m_pFirstChild;
		}
		if (m_pFirstChild.Get() != 0)
		{
			m_pFirstChild->m_pPrevSibling = child;
		}
		m_pFirstChild = child;
		{
			const SePtr<SeGraphNode > parent(this);
			child->SetParent(parent);
		}
		if (last == 0)
		{
			last = child;
		}
		{
			const SePtr<SeGraphNode > tail(last);
			if (m_pFirstChild.Get() != 0)
			{
				m_pFirstChild->m_pPrevSibling = tail;
			}
		}
		SeGraphNode* const node = child;
		node->ModifyNodeBaseFlags(SeNodeBaseFlag_InGraph, 0);
		SeGraphNode_FlagForUpdate(child);
		child->OnAddedToGraphInternal();
		if (child->m_pFirstChild.Get() != 0)
		{
			TraverseDepthFirst(child->m_pFirstChild, &SeGraphNode::SignalDirty);
			TraverseDepthFirst(child->m_pFirstChild, &SeGraphNode::SignalAddedToGraph);
		}
	}
}

// The node goes into the ring of children right behind this one, under the same parent, and joins the graph
// like a new child.
void SeGraphNode::InsertAfter(const SePtr<SeGraphNode >& child)
{
	SlMutexLock lock(m_ClassMutex);
	child->SetParent(GetParent());
	if (m_pNextSibling.Get() != child.Get())
	{
		child->m_pNextSibling = m_pNextSibling;
	}
	if (child.Get() != this)
	{
		m_pNextSibling = child;
	}
	if (child->m_pNextSibling.Get() != 0)
	{
		child->m_pNextSibling->m_pPrevSibling = child;
	}
	child->m_pPrevSibling = SePtr<SeGraphNode >(this);
	if (child->GetPrevSibling().Get() == 0 && child->GetParent().Get() != 0)
	{
		child->GetParent()->m_pFirstChild = child;
	}
	if (child->m_pNextSibling.Get() == 0)
	{
		const SePtr<SeGraphNode > tail(child);
		const SePtr<SeGraphNode >& parent = GetParent();
		if (parent->m_pFirstChild.Get() != 0)
		{
			parent->m_pFirstChild->m_pPrevSibling = tail;
		}
	}
	SeGraphNode* const node = child;
	node->ModifyNodeBaseFlags(SeNodeBaseFlag_InGraph, 0);
	SeGraphNode_FlagForUpdate(child);
	child->OnAddedToGraphInternal();
	if (child->m_pFirstChild.Get() != 0)
	{
		TraverseDepthFirst(child->m_pFirstChild, &SeGraphNode::SignalDirty);
		TraverseDepthFirst(child->m_pFirstChild, &SeGraphNode::SignalAddedToGraph);
	}
}

// A child goes last among the children: the old last child's next sibling, the ring's previous one of
// the first child; it learns its parent and joins the graph like AddChildHead's, subtree too.
void SeGraphNode::AddChildTail(const SePtr<SeGraphNode >& child)
{
	SlMutexLock lock(m_ClassMutex);
	if (m_pFirstChild.Get() == 0)
	{
		m_pFirstChild = child;
	}
	SeGraphNode* const last = GetLastChild();
	if (last != 0 && child.Get() != last)
	{
		last->m_pNextSibling = child;
	}
	child->m_pPrevSibling = SePtr<SeGraphNode >(last);
	{
		const SePtr<SeGraphNode > parent(this);
		child->SetParent(parent);
	}
	{
		const SePtr<SeGraphNode > tail(child);
		if (m_pFirstChild.Get() != 0)
		{
			m_pFirstChild->m_pPrevSibling = tail;
		}
	}
	SeGraphNode* const node = child;
	node->ModifyNodeBaseFlags(SeNodeBaseFlag_InGraph, 0);
	SeGraphNode_FlagForUpdate(child);
	child->OnAddedToGraphInternal();
	if (child->m_pFirstChild.Get() != 0)
	{
		TraverseDepthFirst(child->m_pFirstChild, &SeGraphNode::SignalDirty);
		TraverseDepthFirst(child->m_pFirstChild, &SeGraphNode::SignalAddedToGraph);
	}
}

// The node leaves the graph: its parent hears of it first, then the node comes out of the ring of
// children (its next sibling takes its previous one, its previous sibling or the parent takes its
// next one, and the first child learns the ring's new last child), and it loses its parent and
// siblings. Its subtree is signalled dirty and removed, or with `recursive` set each child is
// removed in turn. Then the in-graph flag goes and OnRemovedFromGraph runs. The node keeps a
// reference to itself while it does this.
void SeGraphNode::RemoveFromGraph(unsigned int recursive)
{
	if ((m_nodeFlags & SeNodeBaseFlag_InGraph) != 0)
	{
		SeGraphNode_FlagForUpdate(this);
	}
	SlMutexLock lock(m_ClassMutex);
	m_refCount.Increment();
	SeGraphNode* last = 0;
	SeGraphNode* const parent = GetParent().Get();
	if (parent != 0)
	{
		last = parent->GetLastChild().Get();
		parent->OnChildRemoveFromGraph(SePtr<SeNodeBase >(this));
	}
	if (m_pNextSibling.Get() != 0)
	{
		m_pNextSibling->m_pPrevSibling = GetPrevSibling();
	}
	else
	{
		last = GetPrevSibling().Get();
	}
	if (GetPrevSibling().Get() != 0)
	{
		GetPrevSibling()->m_pNextSibling = m_pNextSibling;
	}
	else if (parent != 0)
	{
		parent->m_pFirstChild = m_pNextSibling;
	}
	if (parent != 0)
	{
		const SePtr<SeGraphNode > tail(last);
		if (parent->m_pFirstChild.Get() != 0)
		{
			parent->m_pFirstChild->m_pPrevSibling = tail;
		}
	}
	SetParent(SePtr<SeGraphNode >());
	m_pNextSibling = SePtr<SeGraphNode >();
	m_pPrevSibling = SePtr<SeGraphNode >();
	if (recursive != 0)
	{
		SePtr<SeGraphNode > child = m_pFirstChild;
		while (child.Get() != 0)
		{
			const SePtr<SeGraphNode > current(child);
			child = current->m_pNextSibling;
			current->RemoveFromGraph(recursive);
		}
	}
	else if (m_pFirstChild.Get() != 0)
	{
		TraverseDepthFirst(m_pFirstChild, &SeGraphNode::SignalDirty);
		TraverseDepthFirst(m_pFirstChild, &SeGraphNode::SignalRemovedFromGraph);
	}
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_InGraph);
	OnRemovedFromGraph();
	Release();
}

int SeGraphNode::OnReset()
{
	const unsigned int changed = (m_nodeFlags ^ m_editFlags) & kResetFlags;
	ModifyNodeBaseFlags(m_editFlags & changed, changed);
	return 1;
}
