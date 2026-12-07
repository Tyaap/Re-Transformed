#pragma once
#include "NetCollidableType.h"

class SlCollisionListener;

namespace NetCollidable {
class NetCollidableObject
{
public:
    NetCollidableObject() { Reset(); }
    void Reset();  // no PC copy (in line in NetCollidable.cpp)
    explicit NetCollidableObject(int type);
    // NetCollidableObject(int);  // 0x007AFD60

    int m_type; // +0x0
    NetCollidable::NetCollidableUID m_uid; // +0x4
    unsigned int m_phantomId; // +0x8
    SlCollisionListener * m_pListener; // +0xC
    int m_handled; // +0x10
};
}
