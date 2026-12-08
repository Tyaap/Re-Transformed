#pragma once
// The member records of WeaponPodManager that have no class of their own. Guessed: the record's name, every member name
// and the node classes the references point at (nothing else reads them).
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SePtr.h"
#include <list>

// one of the two small records: no reference yet
struct WeaponPodNodeRefs
{
	WeaponPodNodeRefs() : m_unknown0(0)
	{
		m_unknown4 = static_cast<SeNodeBase*>(0);
	}

	unsigned int m_unknown0; // +0x00
	SePtr<SeNodeBase> m_unknown4; // +0x04
	SePtr<SeNodeBase> m_unknownC; // +0x0C
};

// an element of the manager's list (in the original: WeaponPodManager::DynamicWeaponPod)
struct DynamicWeaponPod
{
	SePtr<SeNodeBase> m_unknown0; // +0x00
	SePtr<SeNodeBase> m_unknown8; // +0x08
};

typedef std::list<DynamicWeaponPod> DynamicWeaponPodList;
