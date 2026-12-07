#pragma once
// Hand-written. SeNodeBase's inline members (the PC build has no out-of-line copy; the node release
// error text names SeNodeBase.inl), and its virtuals that read the class's SE_RTTI block (on the Wii U weak
// copies after their first user, RaceApp.cpp, 0x0201AE4C..0x0201B0BC).
#include "SeNodeBase.h"
#include "SeCore/Common/SeRTTI.h"
#include "SlRender/Common/SlInterlocked.h"
#include <string.h>
#include "SlCore/Common/SlDebug.h"

class SeNodeBase;

// ModifyNodeBaseFlags: the flags with "clear" removed and "set" added; when they change the node system is told
// (SeNode_OnFlagsChanged), the flags stored and, in edit mode, kept without bit 3.
inline void SeNodeBase::ModifyNodeBaseFlags(unsigned int set, unsigned int clear)
{
	const unsigned int flags = m_nodeFlags;
	const unsigned int changed = (flags & ~clear) | set;
	if (flags != changed)
	{
		SeNode_OnFlagsChanged(this, flags, changed);
		m_nodeFlags = changed;
		if (SeNodeBase::ms_SystemIsInEditMode != 0)
		{
			m_editFlags = changed & ~8u;
		}
	}
}

// Release: the node's count (+0x18) drops; at zero the node is
// handed on (OnRefCount0, 0x005011A0), below zero the error is printed.
inline void SeNodeBase::Release()
{
	const long remaining = m_refCount.Decrement();
	if (m_refCount.Get() > 0)
	{
		return;
	}
	if (remaining == 0)
	{
		OnRefCount0();
		m_refCount.Get();
		return;
	}
	SlDebugPrintfNoLevel("%s(%d)\n", "z:\\asr2\\trunk\\code\\atg\\sumoengine\\sdk\\secore\\common\\SeNodeBase.inl", 0x102);
	const char* name = m_pName;
	if (name == 0)
	{
		name = "NoName";
	}
	SlDebugPrintf(3, "SeNodeBase::Release Node \"%s\"  Error : Remaining Ref Count =%d (Node ref error -ve)", name, remaining);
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
