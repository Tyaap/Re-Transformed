// OnCreatedObjectFromFile (the hook a loaded node runs; it reaches SeApp's lookup with the same arguments as
// OnPostLoadResolve): a node loaded with a pending parent name is put under that parent when it already exists; otherwise
// it is marked as still waiting for it.
// The SePtr argument is passed by value.
// How SeGraphNode uses the fields (guesses from the code only): flags 0x01000000 = "the parent has not been found yet" (the
// parent word then holds a name), 0x00000080 = the parent word points at a plain string rather than a heap-allocated string
// object; a saved copy of the flags while the editor is running; the name of the parent that is waiting to be resolved.
// Identifiers that are not from the matched symbols are descriptive guesses: SeNode_OnFlagsChanged, the k*
// constants and the parameter names.
#include "SeCore/Common/SeNodeBase.inl"
#include "SeGraphNode.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlCore/Common/SlStringT.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SePtr.h"
#include "SeCore/Common/SeApp.h"

// Forgets the name of a parent that was never found, and clears the flag that says one is wanted.
void SeGraphNode::ResetUnResolvedParent()
{
	if ((m_nodeFlags & SeNodeBaseFlag_ParentUnresolved) != 0)
	{
		if ((m_nodeFlags & SeNodeBaseFlag_FromFile) == 0 && m_pParent != 0)
		{
			delete static_cast<SlStringT<char>*>(static_cast<void*>(m_pParent.Get()));
		}
		m_pParent.Forget();
	}

	ModifyNodeBaseFlags(0, SeNodeBaseFlag_ParentUnresolved);
}

// Attaches this node under the given parent (as its last child) and drops any pending parent name.
void SeGraphNode::ResolveParent(SePtr<SeGraphNode > parent)
{
	ResetUnResolvedParent();

	const SePtr<SeGraphNode > child(this);
	parent->AddChildTail(child);
}

int SeGraphNode::OnCreatedObjectFromFile()
{
	if (m_pParent != 0)
	{
		const unsigned int hash = (m_nodeFlags & SeNodeBaseFlag_FromFile) != 0 ? *reinterpret_cast<unsigned int*>(m_pParent.Get())
			: reinterpret_cast<SlStringT<char> *>(m_pParent.Get())->GetHash();
		SePtr<SeGraphNode > parent = SeApp::ms_pSingleton->FindNodeByUid(hash, 1, 1);
		if (parent.Get() != 0)
		{
			m_pParent.Forget();
			ResolveParent(parent);
		}
		else
		{
			ModifyNodeBaseFlags(SeNodeBaseFlag_ParentUnresolved, 0);
		}
	}
	return 1;
}

// After loading, a node still waiting for its parent (flag 0x01000000) looks the parent's name up through the application
// (FindNodeByUid, definitions and instances) and goes under it; resolved when it has no parent to find or found it (and the
// node base resolved, the same test as IsANode).
int SeGraphNode::OnPostLoadResolve()
{
	int resolved = 1;
	if ((m_nodeFlags & SeNodeBaseFlag_ParentUnresolved) != 0)
	{
		const unsigned int hash = (m_nodeFlags & SeNodeBaseFlag_FromFile) != 0 ? *reinterpret_cast<unsigned int*>(m_pParent.Get())
			: reinterpret_cast<SlStringT<char> *>(m_pParent.Get())->GetHash();
		SePtr<SeGraphNode > parent = SeApp::ms_pSingleton->FindNodeByUid(hash, 1, 1);
		if (parent.Get() != 0)
		{
			ResolveParent(parent);
		}
		else
		{
			resolved = 0;
		}
	}
	return SeNodeBase::OnPostLoadResolve() & resolved;
}
