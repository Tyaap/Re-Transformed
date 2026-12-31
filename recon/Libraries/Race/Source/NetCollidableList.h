#pragma once
#include "NetCollidableObject.h"

class SlCollisionListener;

namespace NetCollidable
{
class NetCollidableList
{
public:
	virtual ~NetCollidableList(); // 0x007AFC50

	void AddObject(NetCollidable::ENetCollidableType type, NetCollidable::NetCollidableUID uid, SlCollisionListener* listener, unsigned char handled,
		unsigned int phantomId);  // 0x007AFAF0
	NetCollidable::NetCollidableObject* FindCollidableObject(NetCollidable::NetCollidableUID uid);  // 0x007AFB60
	NetCollidable::NetCollidableObject* FindCollidableObject(void* listener);  // 0x007AFBA0
	NetCollidable::NetCollidableObject* FindCollidableObjectFromID(unsigned int phantomId);  // 0x007AFBE0
	void ForceNetworkHandled(unsigned int handled);  // 0x007AFC20
	void Reset();  // 0x007AFC90
	void RemoveObject(SlCollisionListener* listener);  // 0x007AFCD0
	NetCollidableList(unsigned int capacity);  // 0x007AFD90

	int m_capacity; // +0x4
	NetCollidable::NetCollidableObject* m_pObjects; // +0x8
	int m_count; // +0xC
};
}
