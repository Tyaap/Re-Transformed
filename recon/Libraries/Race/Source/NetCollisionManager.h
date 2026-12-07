#pragma once
#include "NetCollidableObject.h"
#include "NetCollidableType.h"

class NetMessage_GenericCollidable;
class NetMessage_HandleCollision;
class NetMessage_RacerCollision;
class Racer;
class SlCollisionListener;
class WeaponObject;
namespace NetCollidable { class NetCollidableList; }

class NetCollisionManager
{
public:
    virtual ~NetCollisionManager(); // 0x006B0AA0

    void ForceNetworkHandled(NetCollidable::ENetCollidableType, unsigned int);
    void OnNetMessage_HandleCollision(NetMessage_HandleCollision *message);
    NetCollisionManager();

    // ~NetCollisionManager();  // 0x006B02A0
    void Reset();  // 0x006B02E0
    NetCollidable::NetCollidableObject* FindCollidablePhantomObject(NetCollidable::ENetCollidableType, SlCollisionListener*);  // 0x006B0320
    NetCollidable::NetCollidableObject * FindCollidableObjectFromUID(NetCollidable::ENetCollidableType, NetCollidable::NetCollidableUID);  // 0x006B0380
    NetCollidable::NetCollidableObject * FindCollidablePhantomObjectFromID(int, unsigned int) const;  // 0x006B03E0
    unsigned int GetNextUIDIndex(int);  // 0x006B0420
    void SendNetMessage_PhantomCollision(NetCollidable::ENetCollidableType, SlCollisionListener*, NetCollidable::ENetCollidableType, SlCollisionListener*);  // 0x006B0430
    ::NetMessage_RacerCollision * CreatePhantomRacerCollisionMessage(int, NetCollidable::ENetCollidableType, SlCollisionListener*, Racer*);  // 0x006B0570
    void SendNetMessage_PhantomRacerCollision(NetCollidable::ENetCollidableType, SlCollisionListener*, Racer*, const char*);  // 0x006B0620
    void SendNetMessage_WeaponPodRacerCollision(SlCollisionListener*, Racer*, unsigned int, unsigned int);  // 0x006B06B0
    void SendBeginWeaponPodAttract(SlCollisionListener*, Racer*);  // 0x006B0750
    void SendEndWeaponPodAttract(SlCollisionListener*);  // 0x006B07D0
    // ForceNetworkHandled(NetCollidable::ENetCollidableType, unsigned int);  // 0x006B0850
    void OnOwnerDisconnected(unsigned int);  // 0x006B08A0 [file-fp]
    NetCollidable::ENetCollidableType GetWeaponNetCollidableType(WeaponObject*);  // 0x006B0920
    // NetCollisionManager();  // 0x006B0940
    void AddCollidablePhantom(NetCollidable::ENetCollidableType, SlCollisionListener*, int, const char*, unsigned int, unsigned int);  // 0x006B0B10
    void RemoveCollidablePhantom(NetCollidable::ENetCollidableType, SlCollisionListener*, const char*);  // 0x006B0C10
    // OnNetMessage_HandleCollision(NetMessage_HandleCollision*);  // 0x006B0CA0
    void OnNetMessage_PhantomRacerCollision(::NetMessage_RacerCollision*);  // 0x006B0DA0 [fp-callees]
    void OnNetMessage_BeginWeaponPodAttract(::NetMessage_RacerCollision*);  // 0x006B0E60 [scored]
    void OnNetMessage_EndWeaponPodAttract(::NetMessage_GenericCollidable*);  // 0x006B0EC0

    NetCollidable::NetCollidableList * m_pPodList; // +0x4
    NetCollidable::NetCollidableList * m_pWeaponList; // +0x8
    NetCollidable::NetCollidableList * m_pTriggerList; // +0xC
    NetCollidable::NetCollidableObject m_continualWeapon; // +0x10
    int m_nextUIDIndex[16]; // +0x24
};
