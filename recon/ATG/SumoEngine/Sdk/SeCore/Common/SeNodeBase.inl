#pragma once
// SeNodeBase's inline members, and its virtuals that read the class's SE_RTTI block.
#include "SeNodeBase.h"
#include "SeRTTI.h"
#include "SlRender/Common/SlInterlocked.h"
#include "SlCore/Common/SlDebug.h"
#include <string.h>

class SeNodeBase;

inline bool SeNodeBase::ExchangeFlags(unsigned int from, unsigned int to)
{
	return InterlockedCompareExchange(reinterpret_cast<volatile long*>(&m_nodeFlags), static_cast<long>(to), static_cast<long>(from)) == static_cast<long>(from);
}

inline void SeNodeBase::SetFlagBits(unsigned int bits)
{
	unsigned int flags;
	do
	{
		flags = m_nodeFlags;
	} while (!ExchangeFlags(flags, flags | bits));
}

inline void SeNodeBase::ClearFlagBits(unsigned int bits)
{
	unsigned int flags;
	do
	{
		flags = m_nodeFlags;
	} while (!ExchangeFlags(flags, flags & ~bits));
}

// the flags with "clear" removed and "set" added; when they change the node system is told
// (SeNode_OnFlagsChanged), the flags stored and, in edit mode, kept without bit 3.
inline void SeNodeBase::ModifyNodeBaseFlags(unsigned int set, unsigned int clear)
{
	for (;;)
	{
		const unsigned int flags = m_nodeFlags;
		const unsigned int changed = (flags & ~clear) | set;
		if (flags == changed)
		{
			return;
		}
		if (ExchangeFlags(flags, changed))
		{
			// (the original told the cache before it stored the flags: a pass between the two missed the change)
			SeNode_OnFlagsChanged(this, flags, changed);
			if (SeNodeBase::ms_SystemIsInEditMode != 0)
			{
				m_editFlags = changed & ~SeNodeBaseFlag_EnableRenderDebug;
			}
			return;
		}
	}
}

// the node's count drops; at zero the node is handed on to OnRefCount0, below zero the error is printed.
inline long SeNodeBase::Release()
{
	const long remaining = m_refCount.Decrement();
	if (m_refCount.Get() > 0)
	{
		return remaining;
	}
	if (remaining == 0)
	{
		OnRefCount0();
		return m_refCount.Get();
	}
	SlDebugPrintfNoLevel("%s(%d)\n", "z:\\asr2\\trunk\\code\\atg\\sumoengine\\sdk\\secore\\common\\SeNodeBase.inl", 258);
	const char* name = m_pName;
	if (name == 0)
	{
		name = "NoName";
	}
	SlDebugPrintf(3, "SeNodeBase::Release Node \"%s\"  Error : Remaining Ref Count =%d (Node ref error -ve)", name, remaining);
	return remaining;
}

// the part of the name after its last '|', '\' or '/' ("NoName" without a name)
inline const char* SeNodeBase::GetShortName() const
{
	const char* const name = m_pName;
	if (name != 0)
	{
		const int length = static_cast<int>(strlen(name));
		if (length != 0)
		{
			for (int i = length - 1; i != 0; --i)
			{
				const char c = name[i];
				if (c == '|' || c == '\\' || c == '/')
				{
					return name + i + 1;
				}
			}
			return name;
		}
	}
	return "NoName";
}

inline char* SeNodeBase::GetClassName() const
{
	return const_cast<char*>(GetSE_RTTIPtr()->m_pName);
}

inline SeManagerBase* SeNodeBase::GetManager() const
{
	SeManagerBase** const managerPtr = m_SE_RTTI.m_ppManager;
	if (managerPtr != 0 && *managerPtr != 0)
	{
		return *managerPtr;
	}
	return 0;
}

inline int SeNodeBase::GetClassNameIdHash()
{
	return static_cast<int>(GetSE_RTTIPtr()->m_classId);
}

// the class id of a node: the id in its RTTI block
inline const unsigned int& SeNodeBase::GetClassId()
{
	return GetSE_RTTIPtr()->m_classId;
}

inline int SeNodeBase::GetClassShowInEditor() const
{
	return GetSE_RTTIPtr()->m_classShowInEditor;
}

inline int SeNodeBase::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

inline int SeNodeBase::GetNodeNameIsAFilename() const
{
	return GetSE_RTTIPtr()->m_nodeNameIsAFilename;
}

// The class tests every node kind shares: its class id up the RTTI chain (the base's RTTI), the class
// name, and IsA (the class's run-time type information is, or derives from, the given one). The test
// against another RTTI through the application is in SeApp.h.
inline int SeNodeBase::DerivesFrom(const unsigned int& classId) const
{
	for (const SE_RTTI* rtti = GetSE_RTTIPtr(); rtti != 0; rtti = rtti->m_pParent)
	{
		if (rtti->m_classId == classId)
		{
			return 1;
		}
	}
	return 0;
}

inline int SeNodeBase::DerivesFrom(const char* className) const
{
	return GetSE_RTTIPtr()->DerivesFrom(className);
}

inline int SeNodeBase::IsA(const SE_RTTI& rtti) const
{
	return GetSE_RTTIPtr()->IsA(rtti);
}

inline unsigned int SeNodeBase::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

inline void SeNodeBase::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}
