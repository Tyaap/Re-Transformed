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

	void ForceNetworkHandled(NetCollidable::ENetCollidableType kind, unsigned int handled);  // 0x006B0850
	void OnNetMessage_PhantomCollision(NetMessage_HandleCollision* message);  // 0x006B0CA0
	NetCollisionManager();  // 0x006B0940

	void Reset();  // 0x006B02E0
	NetCollidable::NetCollidableObject* FindCollidablePhantomObject(NetCollidable::ENetCollidableType kind, SlCollisionListener* listener);  // 0x006B0320
	NetCollidable::NetCollidableObject* FindCollidableObjectFromUID(NetCollidable::ENetCollidableType kind, NetCollidable::NetCollidableUID uid);  // 0x006B0380
	NetCollidable::NetCollidableObject* FindCollidablePhantomObjectFromID(int kind, unsigned int id) const;  // 0x006B03E0
	unsigned int GetIndexCount(int owner);  // 0x006B0420
	void SendNetMessage_PhantomCollision(NetCollidable::ENetCollidableType kindA, SlCollisionListener* phantomA, NetCollidable::ENetCollidableType kindB,
		SlCollisionListener* phantomB);  // 0x006B0430
	NetMessage_RacerCollision* CreatePhantomRacerCollisionMessage(int type, NetCollidable::ENetCollidableType kind, SlCollisionListener* phantom, Racer* racer);  // 0x006B0570
	void SendNetMessage_PhantomRacerCollision(NetCollidable::ENetCollidableType kind, SlCollisionListener* phantom, Racer* racer, const char* name);  // 0x006B0620
	void SendNetMessage_WeaponPodRacerCollision(SlCollisionListener* phantom, Racer* racer, unsigned int weaponType, unsigned int weaponCount);  // 0x006B06B0
	void SendNetMessage_BeginWeaponPodAttract(SlCollisionListener* phantom, Racer* racer);  // 0x006B0750
	void SendNetMessage_EndWeaponPodAttract(SlCollisionListener* phantom);  // 0x006B07D0
	void OnOwnerDisconnected(unsigned int owner);  // 0x006B08A0
	NetCollidable::ENetCollidableType GetWeaponNetCollidableType(WeaponObject* weapon);  // 0x006B0920
	void AddCollidablePhantom(NetCollidable::ENetCollidableType kind, SlCollisionListener* phantom, int owner, const char*, NetCollidable::NetCollidableUID,
		unsigned int phantomId);  // 0x006B0B10
	void RemoveCollidablePhantom(NetCollidable::ENetCollidableType kind, SlCollisionListener* listener, const char*);  // 0x006B0C10
	void OnNetMessage_PhantomRacerCollision(NetMessage_RacerCollision* message);  // 0x006B0DA0
	void OnNetMessage_BeginWeaponPodAttract(NetMessage_RacerCollision* message);  // 0x006B0E60
	void OnNetMessage_EndWeaponPodAttract(NetMessage_GenericCollidable* message);  // 0x006B0EC0

	NetCollidable::NetCollidableList* m_pPodList; // +0x4
	NetCollidable::NetCollidableList* m_pWeaponList; // +0x8
	NetCollidable::NetCollidableList* m_pTriggerList; // +0xC
	NetCollidable::NetCollidableObject m_continualWeapon; // +0x10
	int m_nextUIDIndex[16]; // +0x24
};
