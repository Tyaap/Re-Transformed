#pragma once
// Hand-written. A node reference cleared, then the node released (SeNodeBase::Release); the PC
// build has an out-of-line copy for ShaderDefinitionBaseNode.
#include "SeCore/Common/SeNodeBase.inl"

class SeNodeBase;

namespace SeNodeRelease
{
	// a node reference cleared, then the node released
	template <typename T>
	inline void Release(T*& reference)
	{
		T* const node = reference;
		if (node == 0)
		{
			return;
		}
		reference = 0;
		static_cast<SeNodeBase*>(node)->Release();
	}

	// the same for a node pointer held in place
	template <typename T>
	inline void Release(SePtr<T>& pointer)
	{
		Release(pointer.Node());
	}
}
