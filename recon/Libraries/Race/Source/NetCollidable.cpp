// A fixed-capacity array of NetCollidableObjects (capacity, the objects, count) describing the objects other machines may collide with:
// looked up by their short uid, by the phantom's id or (NetCollisionManager.cpp) by their phantom's collision listener.
// The names of the members past the original's ones (uid, listener, handled) are descriptive.
#include "Libraries/Race/Source/NetCollidable.h"
#include "NetCollidableList.h"
#include "NetCollidableObject.h"
#include "SlMemory/Common/SlMemory.h"

class SlCollisionListener;

NetCollidable::NetCollidableUID g_NetCollidable_DefaultId;                            // 0x00C4BB5C

// Every object of a list (up to its capacity) goes back to unused: kind 4, the invalid UID, no
// listener, handled.
void NetCollidable::NetCollidableList::Reset()
{
	for (int i = 0; i < m_capacity; ++i)
	{
		m_pObjects[i].Reset();
	}
}

// The last object takes the listener's place and its own slot goes back to unused.
void NetCollidable::NetCollidableList::RemoveObject(SlCollisionListener* listener)
{
	for (int i = 0; i < m_count; ++i)
	{
		if (listener == m_pObjects[i].m_pListener)
		{
			--m_count;
			m_pObjects[i] = m_pObjects[m_count];
			m_pObjects[m_count].Reset();
			return;
		}
	}
}

void NetCollidable::NetCollidableList::AddObject(NetCollidable::ENetCollidableType type, NetCollidable::NetCollidableUID uid, SlCollisionListener* listener, unsigned char handled, unsigned int phantomId)
{
	if (m_count < m_capacity)
	{
		NetCollidable::NetCollidableObject& object = m_pObjects[m_count];
		object.m_type = type;
		object.m_uid = uid;
		object.m_pListener = listener;
		object.m_handled = handled;
		object.m_phantomId = phantomId;
		m_count = m_count + 1;
	}
}

NetCollidable::NetCollidableObject* NetCollidable::NetCollidableList::FindCollidableObject(NetCollidable::NetCollidableUID uid)
{
	for (int i = 0; i < m_count; ++i)
	{
		if (uid.m_value == m_pObjects[i].m_uid.m_value)
		{
			return &m_pObjects[i];
		}
	}
	return 0;
}

// the object added for this listener (its phantom's)
NetCollidable::NetCollidableObject* NetCollidable::NetCollidableList::FindCollidableObject(void* listener)
{
	const int count = m_count;
	NetCollidable::NetCollidableObject* const objects = m_pObjects;
	for (int i = 0; i < count; ++i)
	{
		if (listener == objects[i].m_pListener)
		{
			return &objects[i];
		}
	}
	return 0;
}

// the object added for the phantom with this id
NetCollidable::NetCollidableObject* NetCollidable::NetCollidableList::FindCollidableObjectFromID(unsigned int phantomId)
{
	for (int i = 0; i < m_count; ++i)
	{
		if (phantomId == m_pObjects[i].m_phantomId)
		{
			return &m_pObjects[i];
		}
	}
	return 0;
}

// every object in use (with a listener) marked handled or not
void NetCollidable::NetCollidableList::ForceNetworkHandled(unsigned int handled)
{
	for (int i = 0; i < m_count; ++i)
	{
		if (m_pObjects[i].m_pListener != 0)
		{
			m_pObjects[i].m_handled = handled;
		}
	}
}

NetCollidable::NetCollidableList::~NetCollidableList()
{
}

// The list's fixed array of free objects (the object's default constructor resets it).
NetCollidable::NetCollidableList::NetCollidableList(unsigned int capacity)
	: m_capacity(capacity), m_count(0)
{
	m_pObjects = new NetCollidable::NetCollidableObject[capacity];
}

// unused: kind 4, the default id, no listener, handled
void NetCollidable::NetCollidableObject::Reset()
{
	m_type = 4;
	m_uid = g_NetCollidable_DefaultId;
	m_pListener = 0;
	m_handled = 1;
}

// An object of a kind: the default id, no listener, handled.
NetCollidable::NetCollidableObject::NetCollidableObject(int type)
{
	Reset();
	m_type = type;
}
