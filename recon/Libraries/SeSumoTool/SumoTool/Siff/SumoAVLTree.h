#pragma once
// SumoAVLTree. The nodes are the objects themselves; the
// Hook is a type of the node's class whose inline statics give a node's key and its links (depth, left, right,
// parent). A node's depth is its longest way down; a side more than one deeper than the other is rotated up,
// and a rebalance walks from the changed node to the root. Lower keys go left.
// Instances: the scenes (SceneManager's tree, CSceneEntry::TreeHook), the render callbacks (CSumoToolCallbackClass::hook1),
// the render lists (SmoToolRenderList::SmoToolRenderListHook) and the tool objects (CToolTreeNode::ToolTreeTreeHook).
template <class Key, class T, class Hook, bool B>
class SumoAVLTree
{
public:
	SumoAVLTree() : m_pRoot(0) {}

	T* Find(const Key& key) const;
	int GetBalance(T* node);
	void RecalculateDepth(T* node);
	T* RotateLL(T** link);
	T* RotateLR(T** link);
	T* RotateRR(T** link);
	T* RotateRL(T** link);
	void BalanceNodes(T* node);
	bool InsertTree(T* node);
	bool Insert(T* node);
	bool Remove(T* node);

	T* m_pRoot; // +0x00
};

// the node with the key, or none
template <class Key, class T, class Hook, bool B>
inline T* SumoAVLTree<Key, T, Hook, B>::Find(const Key& key) const
{
	T* node = m_pRoot;
	while (node != 0)
	{
		const Key nodeKey = Hook::GetKey(node);
		if (!(nodeKey < key) && !(key < nodeKey))
		{
			return node;
		}
		node = nodeKey < key ? Hook::GetRight(node) : Hook::GetLeft(node);
	}
	return 0;
}

// the node's depth from its children's; the left depth less the right
template <class Key, class T, class Hook, bool B>
inline int SumoAVLTree<Key, T, Hook, B>::GetBalance(T* node)
{
	int left = 0;
	int right = 0;
	if (Hook::GetLeft(node) != 0)
	{
		left = Hook::GetDepth(Hook::GetLeft(node)) + 1;
	}
	if (Hook::GetRight(node) != 0)
	{
		right = Hook::GetDepth(Hook::GetRight(node)) + 1;
	}
	if (left > right)
	{
		Hook::GetDepth(node) = left;
	}
	else
	{
		Hook::GetDepth(node) = right;
	}
	return left - right;
}

// the node's depth from its children's
template <class Key, class T, class Hook, bool B>
inline void SumoAVLTree<Key, T, Hook, B>::RecalculateDepth(T* node)
{
	int left = 0;
	int right = 0;
	if (Hook::GetLeft(node) != 0)
	{
		left = Hook::GetDepth(Hook::GetLeft(node)) + 1;
	}
	if (Hook::GetRight(node) != 0)
	{
		right = Hook::GetDepth(Hook::GetRight(node)) + 1;
	}
	if (left > right)
	{
		Hook::GetDepth(node) = left;
	}
	else
	{
		Hook::GetDepth(node) = right;
	}
}

// the node at the link goes down to the right of its left child
template <class Key, class T, class Hook, bool B>
inline T* SumoAVLTree<Key, T, Hook, B>::RotateLL(T** link)
{
	T* const node = *link;
	T* const top = Hook::GetLeft(node);
	T* const moved = Hook::GetRight(top);
	*link = top;
	Hook::GetParent(top) = Hook::GetParent(node);
	Hook::GetRight(top) = node;
	Hook::GetParent(node) = top;
	Hook::GetLeft(node) = moved;
	if (moved != 0)
	{
		Hook::GetParent(moved) = node;
	}
	RecalculateDepth(node);
	RecalculateDepth(top);
	return top;
}

// the node at the link goes down to the left of its right child
template <class Key, class T, class Hook, bool B>
inline T* SumoAVLTree<Key, T, Hook, B>::RotateRR(T** link)
{
	T* const node = *link;
	T* const top = Hook::GetRight(node);
	T* const moved = Hook::GetLeft(top);
	*link = top;
	Hook::GetParent(top) = Hook::GetParent(node);
	Hook::GetLeft(top) = node;
	Hook::GetParent(node) = top;
	Hook::GetRight(node) = moved;
	if (moved != 0)
	{
		Hook::GetParent(moved) = node;
	}
	RecalculateDepth(node);
	RecalculateDepth(top);
	return top;
}

// The left child's right child comes up over both.
template <class Key, class T, class Hook, bool B>
T* SumoAVLTree<Key, T, Hook, B>::RotateLR(T** link)
{
	T* const node = *link;
	T* const left = Hook::GetLeft(node);
	T* const top = Hook::GetRight(left);
	T* const movedLeft = Hook::GetLeft(top);
	T* const movedRight = Hook::GetRight(top);
	*link = top;
	Hook::GetParent(top) = Hook::GetParent(node);
	Hook::GetLeft(top) = left;
	Hook::GetParent(left) = top;
	Hook::GetRight(top) = node;
	Hook::GetParent(node) = top;
	Hook::GetRight(left) = movedLeft;
	if (movedLeft != 0)
	{
		Hook::GetParent(movedLeft) = left;
	}
	Hook::GetLeft(node) = movedRight;
	if (movedRight != 0)
	{
		Hook::GetParent(movedRight) = node;
	}
	RecalculateDepth(left);
	RecalculateDepth(node);
	RecalculateDepth(top);
	return top;
}

// The right child's left child comes up over both.
template <class Key, class T, class Hook, bool B>
T* SumoAVLTree<Key, T, Hook, B>::RotateRL(T** link)
{
	T* const node = *link;
	T* const right = Hook::GetRight(node);
	T* const top = Hook::GetLeft(right);
	T* const movedLeft = Hook::GetLeft(top);
	T* const movedRight = Hook::GetRight(top);
	*link = top;
	Hook::GetParent(top) = Hook::GetParent(node);
	Hook::GetLeft(top) = node;
	Hook::GetParent(node) = top;
	Hook::GetRight(top) = right;
	Hook::GetParent(right) = top;
	Hook::GetRight(node) = movedLeft;
	if (movedLeft != 0)
	{
		Hook::GetParent(movedLeft) = node;
	}
	Hook::GetLeft(right) = movedRight;
	if (movedRight != 0)
	{
		Hook::GetParent(movedRight) = right;
	}
	RecalculateDepth(node);
	RecalculateDepth(right);
	RecalculateDepth(top);
	return top;
}

// From the node up to the root: depths again, and rotations while the sides differ by more than one.
template <class Key, class T, class Hook, bool B>
void SumoAVLTree<Key, T, Hook, B>::BalanceNodes(T* node)
{
	while (node != 0)
	{
		T** link = &m_pRoot;
		T* const parent = Hook::GetParent(node);
		if (parent != 0)
		{
			link = Hook::GetLeft(parent) == node ? &Hook::GetLeft(parent) : &Hook::GetRight(parent);
		}
		int balance = GetBalance(node);
		while (balance < -1 || balance > 1)
		{
			if (balance > 1)
			{
				if (GetBalance(Hook::GetLeft(node)) < 0)
				{
					node = RotateLR(link);
				}
				else
				{
					node = RotateLL(link);
				}
			}
			else
			{
				if (GetBalance(Hook::GetRight(node)) > 0)
				{
					node = RotateRL(link);
				}
				else
				{
					node = RotateRR(link);
				}
			}
			balance = GetBalance(node);
		}
		node = Hook::GetParent(node);
	}
}

// A key already there stays and the insert fails.
template <class Key, class T, class Hook, bool B>
bool SumoAVLTree<Key, T, Hook, B>::InsertTree(T* node)
{
	T* at = m_pRoot;
	if (at == 0)
	{
		m_pRoot = node;
		return true;
	}
	const Key key = Hook::GetKey(node);
	do
	{
		T* next;
		if (Hook::GetKey(at) < key)
		{
			next = Hook::GetRight(at);
			if (next == 0)
			{
				Hook::GetRight(at) = node;
				Hook::GetParent(node) = at;
				BalanceNodes(at);
				return true;
			}
		}
		else
		{
			if (Hook::GetKey(at) <= key)
			{
				return false;
			}
			next = Hook::GetLeft(at);
			if (next == 0)
			{
				Hook::GetLeft(at) = node;
				Hook::GetParent(node) = at;
				BalanceNodes(at);
				return true;
			}
		}
		at = next;
	} while (at != 0);
	BalanceNodes(at);
	return true;
}

// the node's links cleared, then into the tree
template <class Key, class T, class Hook, bool B>
inline bool SumoAVLTree<Key, T, Hook, B>::Insert(T* node)
{
	Hook::GetLeft(node) = 0;
	Hook::GetRight(node) = 0;
	Hook::GetParent(node) = 0;
	Hook::GetDepth(node) = 0;
	return InsertTree(node);
}

// A node with two children gives its place to the rightmost node of its left side. The tree is
// balanced again from where the structure changed, and the node comes out with no links.
template <class Key, class T, class Hook, bool B>
bool SumoAVLTree<Key, T, Hook, B>::Remove(T* node)
{
	if (node == 0)
	{
		return false;
	}
	T** link;
	T* const parent = Hook::GetParent(node);
	if (parent == 0)
	{
		if (m_pRoot != node)
		{
			return false;
		}
		link = &m_pRoot;
	}
	else
	{
		link = Hook::GetLeft(parent) == node ? &Hook::GetLeft(parent) : &Hook::GetRight(parent);
	}
	T* changed;
	if (Hook::GetLeft(node) != 0 && Hook::GetRight(node) != 0)
	{
		T* last = Hook::GetLeft(node);
		while (last != 0)
		{
			T* const right = Hook::GetRight(last);
			if (right == 0)
			{
				break;
			}
			last = right;
		}
		if (last == Hook::GetLeft(node))
		{
			*link = last;
			Hook::GetParent(last) = Hook::GetParent(node);
			Hook::GetRight(last) = Hook::GetRight(node);
			if (Hook::GetRight(last) != 0)
			{
				Hook::GetParent(Hook::GetRight(last)) = last;
			}
			changed = last;
		}
		else
		{
			changed = Hook::GetParent(last);
			Hook::GetRight(changed) = Hook::GetLeft(last);
			if (Hook::GetLeft(last) != 0)
			{
				Hook::GetParent(Hook::GetLeft(last)) = Hook::GetParent(last);
			}
			*link = last;
			Hook::GetParent(last) = Hook::GetParent(node);
			Hook::GetLeft(last) = Hook::GetLeft(node);
			if (Hook::GetLeft(last) != 0)
			{
				Hook::GetParent(Hook::GetLeft(last)) = last;
			}
			Hook::GetRight(last) = Hook::GetRight(node);
			if (Hook::GetRight(last) != 0)
			{
				Hook::GetParent(Hook::GetRight(last)) = last;
			}
		}
	}
	else
	{
		if (Hook::GetLeft(node) != 0)
		{
			*link = Hook::GetLeft(node);
			Hook::GetParent(Hook::GetLeft(node)) = Hook::GetParent(node);
		}
		else if (Hook::GetRight(node) != 0)
		{
			*link = Hook::GetRight(node);
			Hook::GetParent(Hook::GetRight(node)) = Hook::GetParent(node);
		}
		else
		{
			*link = 0;
		}
		changed = Hook::GetParent(node);
	}
	BalanceNodes(changed);
	Hook::GetLeft(node) = 0;
	Hook::GetRight(node) = 0;
	Hook::GetParent(node) = 0;
	Hook::GetDepth(node) = 0;
	return true;
}
