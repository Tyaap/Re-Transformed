#pragma once
#include "NetCollidableObject.h"

class SlCollisionListener;

namespace NetCollidable {
class NetCollidableList
{
public:
    virtual ~NetCollidableList(); // 0x007AFC50

    void AddObject(NetCollidable::ENetCollidableType, NetCollidable::NetCollidableUID, SlCollisionListener*, unsigned char, unsigned int);  // 0x007AFAF0
    NetCollidable::NetCollidableObject * FindCollidableObject(NetCollidable::NetCollidableUID);  // 0x007AFB60
    NetCollidable::NetCollidableObject* FindCollidableObject(void*);  // 0x007AFBA0
    NetCollidable::NetCollidableObject * FindCollidableObjectFromID(unsigned int);  // 0x007AFBE0
    void ForceNetworkHandled(unsigned int);  // 0x007AFC20
    void Reset();  // 0x007AFC90
    void RemoveObject(SlCollisionListener*);  // 0x007AFCD0
    NetCollidableList(unsigned int);  // 0x007AFD90

    int m_capacity; // +0x4
    NetCollidable::NetCollidableObject * m_pObjects; // +0x8
    int m_count; // +0xC
};
}
