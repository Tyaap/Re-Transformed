// A collision object of the sweep and prune world: white, active, in no world and with no unique id
// yet. Becoming visible takes an id from the world (a freed one first, else the next); becoming
// invisible gives it back. Frozen objects need an id: without one the frozen bits are cleared.
#include "SlMemory/Common/SlMemory.h"
#include "SlCollisionObjectClasses.h"
#include "SlPhysics/Common/Shared/SlCollisionWorldClasses.h"
#include "SlCore/Common/SlColourStatic.h"

SlCollisionObjectBase::SlCollisionObjectBase()
{
	m_debugColour = SlColourStatic<SlColourRGBA>::WHITE.m_packed;
	m_collisionEnabled = 1;
	m_typeFlags = kType_CollisionObjectBase;
	m_stateFlags = 0;
	m_pWorld = 0;
	m_uniqueID = kNoUniqueID;
	m_pUserData = 0;
	m_userFlags = 0;
	m_name[0] = 0;
	SetActive(true);
	if (m_uniqueID == kNoUniqueID)
	{
		m_stateFlags &= ~kState_Frozen;
	}
}

void SlCollisionObjectBase::UpdateSAPVisibility(unsigned int visible)
{
	SlCollisionWorld* const world = m_pWorld;
	if (world == 0)
	{
		return;
	}
	// not in the original: the lock (the loading threads add and remove objects while the main thread shows and hides others)
	const SlMutexLock lock(world->m_mutex);
	if (visible == 0)
	{
		if (m_uniqueID != kNoUniqueID)
		{
			world->m_freeUniqueIDs.PushBack(m_uniqueID);
			m_uniqueID = kNoUniqueID;
		}
		return;
	}
	if (m_uniqueID != kNoUniqueID)
	{
		return;
	}
	SlCoreArray<unsigned int>& freeIDs = world->m_freeUniqueIDs;
	if (freeIDs.m_count != 0)
	{
		--freeIDs.m_count;
		m_uniqueID = static_cast<unsigned short>(freeIDs.m_pData[freeIDs.m_count]);
		return;
	}
	m_uniqueID = world->m_nextUniqueID++;
}
