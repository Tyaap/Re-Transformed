#include "NetCollisionManager.h"
#include "NetMessage_GenericCollidable.h"
#include "NetMessage_HandleCollision.h"
#include "NetMessage_RacerCollision.h"
#include "NetMessage_RacerWeaponPodCollision.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "RaceNetMessageFactory.h"
#include "RaceNetworkManager.h"
#include "Racer.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomNode.h"
#include "Libraries/Race/Source/RacingGame/WeaponObject.h"
#include "WeaponManager.h"
#include "WeaponObjectCollision.h"
#include "Libraries/WeaponPodManager/Common/Source/WeaponPodNode.h"
#include "NetCollidableList.h"
#include "NetCollidableObject.h"
#include "Libraries/SumoNet/SumoNet/NetMessageManager.h"
#include "Libraries/Race/Source/RacingGame/WeaponType.h"
#include "SlMemory/Common/SlMemory.h"
#include "NetworkLogFileEvent.h"
#include "NetCollidable.h"
#include "VehicleAudioTweaks.h"
#include <string.h>

// A weapon pod starts or stops pulling a racer in: the pod's network object (found by its
// phantom in the pod list) goes out in a begin message (with the racer) or an end message, made by
// the race network manager's message factory and sent by its message manager.

// Resetting empties the three lists and the per player uid indices (the first back to 1).
void NetCollisionManager::Reset()
{
	m_pPodList->Reset();
	m_pWeaponList->Reset();
	m_pTriggerList->Reset();
	memset(m_nextUIDIndex, 0, sizeof(m_nextUIDIndex));
	m_nextUIDIndex[0] = 1;
}

// Finding an object by its phantom's collision listener: in the list of its kind, or the single
// continual weapon object.
NetCollidable::NetCollidableObject* NetCollisionManager::FindCollidablePhantomObject(NetCollidable::ENetCollidableType kind, SlCollisionListener* listener)
{
	switch (kind)
	{
	case NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON_POD:
		return m_pPodList->FindCollidableObject(listener);
	case NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON:
		return m_pWeaponList->FindCollidableObject(listener);
	case NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON_CONTINUAL:
		return &m_continualWeapon;
	case NetCollidable::NET_COLLIDABLE_PHANTOM_TRIGGER:
		return m_pTriggerList->FindCollidableObject(listener);
	default:
		return 0;
	}
}

NetCollidable::NetCollidableObject* NetCollisionManager::FindCollidableObjectFromUID(NetCollidable::ENetCollidableType kind, NetCollidable::NetCollidableUID uid)
{
	switch (kind)
	{
	case NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON_POD:
		return m_pPodList->FindCollidableObject(uid);
	case NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON:
		return m_pWeaponList->FindCollidableObject(uid);
	case NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON_CONTINUAL:
		return &m_continualWeapon;
	case NetCollidable::NET_COLLIDABLE_PHANTOM_TRIGGER:
		return m_pTriggerList->FindCollidableObject(uid);
	default:
		return 0;
	}
}

// A phantom object is looked up by id in the weapon pod list or the trigger list.
NetCollidable::NetCollidableObject* NetCollisionManager::FindCollidablePhantomObjectFromID(int kind, unsigned int id) const
{
	if (kind == NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON_POD)
	{
		return m_pPodList->FindCollidableObjectFromID(id);
	}
	if (kind == NetCollidable::NET_COLLIDABLE_PHANTOM_TRIGGER)
	{
		return m_pTriggerList->FindCollidableObjectFromID(id);
	}
	return 0;
}

unsigned int NetCollisionManager::GetIndexCount(int owner)
{
	return m_nextUIDIndex[owner];
}

void NetCollisionManager::SendNetMessage_PhantomCollision(NetCollidable::ENetCollidableType kindA, SlCollisionListener* phantomA,
	NetCollidable::ENetCollidableType kindB, SlCollisionListener* phantomB)
{
	SumoNet::NetMessageManager* const sender = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pMessageManager;
	RaceNetMessageFactory* const factory = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pMessageFactory;
	NetCollidable::NetCollidableObject* const objectA = FindCollidablePhantomObject(kindA, phantomA);
	NetCollidable::NetCollidableObject* const objectB = FindCollidablePhantomObject(kindB, phantomB);
	if (factory == 0 || sender == 0 || objectA == 0 || objectB == 0)
	{
		return;
	}
	NetMessage_HandleCollision* const message = static_cast<NetMessage_HandleCollision*>(factory->CreateMessage(RaceNetMessageFactory::kMessage_HandleCollision));
	if (message == 0)
	{
		return;
	}
	message->SetObjects(objectA, objectB);
	RaceNetDebugPrintf("Sending phantom collision message for object 0x%x type %s and object 0x%x type %s\n", phantomA,
		s_NetCollidablePhantomNames[kindA], phantomB, s_NetCollidablePhantomNames[kindB]);
	sender->SendMessage(message, 0);
}

NetMessage_RacerCollision* NetCollisionManager::CreatePhantomRacerCollisionMessage(int type, NetCollidable::ENetCollidableType kind, SlCollisionListener* phantom, Racer* racer)
{
	RaceNetMessageFactory* const factory = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pMessageFactory;
	NetCollidable::NetCollidableObject* object;
	switch (kind)
	{
	case NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON_POD:
		object = m_pPodList->FindCollidableObject(phantom);
		break;
	case NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON:
		object = m_pWeaponList->FindCollidableObject(phantom);
		break;
	case NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON_CONTINUAL:
		object = &m_continualWeapon;
		break;
	case NetCollidable::NET_COLLIDABLE_PHANTOM_TRIGGER:
		object = m_pTriggerList->FindCollidableObject(phantom);
		break;
	default:
		object = 0;
		break;
	}
	NetMessage_RacerCollision* message = 0;
	if (factory != 0 && object != 0 && racer != 0)
	{
		message = static_cast<NetMessage_RacerCollision*>(factory->CreateMessage(type));
		if (message != 0)
		{
			message->SetParameters(racer->m_index, object);
		}
	}
	return message;
}

void NetCollisionManager::SendNetMessage_PhantomRacerCollision(NetCollidable::ENetCollidableType kind, SlCollisionListener* phantom, Racer* racer, const char* name)
{
	SumoNet::NetMessageManager* const sender = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pMessageManager;
	NetMessage_RacerCollision* const message = CreatePhantomRacerCollisionMessage(RaceNetMessageFactory::kMessage_PhantomRacerCollision, kind, phantom, racer);
	if (message == 0)
	{
		return;
	}
	if (name != 0)
	{
		RaceNetDebugPrintf("Sending phantom-racer collision message for object 0x%x type %s (%s) and racer %i\n", phantom, s_NetCollidablePhantomNames[kind], name, racer->m_index);
	}
	else
	{
		RaceNetDebugPrintf("Sending phantom-racer collision message for object 0x%x type %s and racer %i\n", phantom, s_NetCollidablePhantomNames[kind], racer->m_index);
	}
	sender->SendMessage(message, 0);
}

void NetCollisionManager::SendNetMessage_WeaponPodRacerCollision(SlCollisionListener* phantom, Racer* racer, unsigned int weaponType, unsigned int weaponCount)
{
	RaceNetMessageFactory* const factory = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pMessageFactory;
	SumoNet::NetMessageManager* const sender = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pMessageManager;
	NetCollidable::NetCollidableObject* const object = m_pPodList->FindCollidableObject(phantom);
	if (factory == 0 || object == 0 || racer == 0)
	{
		return;
	}
	NetMessage_RacerWeaponPodCollision* const message =
		static_cast<NetMessage_RacerWeaponPodCollision*>(factory->CreateMessage(RaceNetMessageFactory::kMessage_RacerWeaponPodCollision));
	if (message == 0)
	{
		return;
	}
	message->SetParameters(racer->m_index, object);
	message->SetWeaponType(weaponType);
	message->SetWeaponCount(weaponCount);
	RaceNetDebugPrintf("Sending pod-racer collision message for object 0x%x and racer %i\n", phantom, racer->m_index);
	sender->SendMessage(message, 0);
}

void NetCollisionManager::SendNetMessage_BeginWeaponPodAttract(SlCollisionListener* phantom, Racer* racer)
{
	RaceNetMessageFactory* const factory = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pMessageFactory;
	SumoNet::NetMessageManager* const sender = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pMessageManager;
	NetCollidable::NetCollidableObject* const object = m_pPodList->FindCollidableObject(phantom);
	if (factory == 0 || object == 0 || racer == 0)
	{
		return;
	}
	NetMessage_RacerCollision* const message = static_cast<NetMessage_RacerCollision*>(factory->CreateMessage(RaceNetMessageFactory::kMessage_BeginWeaponPodAttract));
	if (message == 0)
	{
		return;
	}
	message->SetParameters(racer->m_index, object);
	RaceNetDebugPrintf("Sending begin weapon pod attract message for object 0x%x and racer %i\n", phantom, racer->m_index);
	sender->SendMessage(message, 0);
}

void NetCollisionManager::SendNetMessage_EndWeaponPodAttract(SlCollisionListener* phantom)
{
	SumoNet::NetMessageManager* const sender = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pMessageManager;
	RaceNetMessageFactory* const factory = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pMessageFactory;
	if (factory == 0 || sender == 0 || phantom == 0)
	{
		return;
	}
	NetCollidable::NetCollidableObject* const object =
		RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_collisionManager.m_pPodList->FindCollidableObject(phantom);
	if (object == 0)
	{
		return;
	}
	NetMessage_GenericCollidable* const message = static_cast<NetMessage_GenericCollidable*>(factory->CreateMessage(RaceNetMessageFactory::kMessage_EndWeaponPodAttract));
	if (message == 0)
	{
		return;
	}
	message->SetObject(object);
	RaceNetDebugPrintf("Sending end weapon pod attract message for object 0x%x.\n", phantom);
	sender->SendMessage(message, 0);
}

// every object of a kind's list (pods, weapons, triggers) marked handled or not
void NetCollisionManager::ForceNetworkHandled(NetCollidable::ENetCollidableType kind, unsigned int handled)
{
	switch (kind)
	{
	case NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON_POD:
		m_pPodList->ForceNetworkHandled(handled);
		break;
	case NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON:
		m_pWeaponList->ForceNetworkHandled(handled);
		break;
	case NetCollidable::NET_COLLIDABLE_PHANTOM_TRIGGER:
		m_pTriggerList->ForceNetworkHandled(handled);
		break;
	}
}

void NetCollisionManager::OnOwnerDisconnected(unsigned int owner)
{
	// the weapons the leaving player owned are taken out of play
	for (int i = 0; i < m_pWeaponList->m_count; ++i)
	{
		NetCollidable::NetCollidableObject& object = m_pWeaponList->m_pObjects[i];
		if ((object.m_uid.m_value & NetCollidable::NetCollidableUID::kOwnerMask) == owner)
		{
			object.m_handled = 1;
			WeaponObjectCollision* const collision = static_cast<WeaponObjectCollision*>(object.m_pListener);
			if (collision != 0)
			{
				WeaponObject* const weapon = collision->m_pWeapon;
				if (weapon != 0)
				{
					weapon->m_scoreBlock = 0;
					weapon->SetKill(0);
					weapon->m_quietDestroy = 1;
				}
			}
		}
	}
	m_nextUIDIndex[owner] = 0;
}

// A weapon's net collidable type: continual (2) for a continually firing weapon type, else 1. No weapon type counts as
// continually firing, so every weapon is type 1.
NetCollidable::ENetCollidableType NetCollisionManager::GetWeaponNetCollidableType(WeaponObject* weapon)
{
	return WeaponManager::IsTypeContinualFiring(weapon->m_type) != 0 ? NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON_CONTINUAL : NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON;
}

// The three lists (0x200 pods, 0x40 weapons, 0x200 others), all empty, and uids from 1.
NetCollisionManager::NetCollisionManager()
	: m_continualWeapon(2)
{
	m_pPodList = new NetCollidable::NetCollidableList(512);
	m_pWeaponList = new NetCollidable::NetCollidableList(64);
	m_pTriggerList = new NetCollidable::NetCollidableList(512);
	Reset();
}

void NetCollisionManager::AddCollidablePhantom(NetCollidable::ENetCollidableType kind, SlCollisionListener* phantom, int owner, const char*,
	NetCollidable::NetCollidableUID, unsigned int phantomId)
{
	if (FindCollidablePhantomObject(kind, phantom) != 0)
	{
		return;
	}
	NetCollidable::NetCollidableUID uid;
	uid.m_value = static_cast<unsigned short>((m_nextUIDIndex[owner]++ << 4) | (owner & 0xF));
	if (m_nextUIDIndex[owner] >= 0x1000)
	{
		RaceNetDebugPrintf("UID index for owner %i has looped.\n", owner);
		m_nextUIDIndex[owner] = 0;
	}
	switch (kind)
	{
	case NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON_POD:
		m_pPodList->AddObject(NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON_POD, uid, phantom, 1, phantomId);
		break;
	case NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON:
		m_pWeaponList->AddObject(NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON, uid, phantom, 0, phantomId);
		break;
	case NetCollidable::NET_COLLIDABLE_PHANTOM_TRIGGER:
		m_pTriggerList->AddObject(NetCollidable::NET_COLLIDABLE_PHANTOM_TRIGGER, uid, phantom, 1, phantomId);
		break;
	}
}

NetCollisionManager::~NetCollisionManager()
{
	delete m_pPodList;
	delete m_pWeaponList;
	delete m_pTriggerList;
}

// A phantom known to its kind's list leaves it. The continual weapon object is never removed; the name
// argument is not used.
void NetCollisionManager::RemoveCollidablePhantom(NetCollidable::ENetCollidableType kind, SlCollisionListener* listener, const char*)
{
	if (FindCollidablePhantomObject(kind, listener) != 0)
	{
		switch (kind)
		{
		case NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON_POD:
			m_pPodList->RemoveObject(listener);
			break;
		case NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON:
			m_pWeaponList->RemoveObject(listener);
			break;
		case NetCollidable::NET_COLLIDABLE_PHANTOM_TRIGGER:
			m_pTriggerList->RemoveObject(listener);
			break;
		}
	}
}

// Two objects met: weapons cancel each other out or against the continual weapon; a trigger
// phantom hears of the weapon that hit it, or of the continual weapon.
void NetCollisionManager::OnNetMessage_PhantomCollision(NetMessage_HandleCollision* message)
{
	NetCollidable::NetCollidableObject* first = 0;
	NetCollidable::NetCollidableObject* second = 0;
	message->GetObjects(first, second);
	if (first == 0 || second == 0)
	{
		return;
	}
	switch (first->m_type)
	{
	case NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON:
		if (second->m_type == NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON)
		{
			WeaponObjectCollision* const weaponCollision = static_cast<WeaponObjectCollision*>(first->m_pListener);
			WeaponObject* const weapon = weaponCollision != 0 ? weaponCollision->m_pWeapon : 0;
			WeaponObjectCollision* const otherCollision = static_cast<WeaponObjectCollision*>(second->m_pListener);
			WeaponObject* const other = otherCollision != 0 ? otherCollision->m_pWeapon : 0;
			if (weapon != 0 && other != 0)
			{
				weapon->OnCollisionNetMessage(other);
			}
		}
		else if (second->m_type == NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON_CONTINUAL)
		{
			WeaponObjectCollision* const weaponCollision = static_cast<WeaponObjectCollision*>(first->m_pListener);
			WeaponObject* const weapon = weaponCollision != 0 ? weaponCollision->m_pWeapon : 0;
			if (weapon != 0)
			{
				weapon->OnCollisionNetMessage(static_cast<WeaponObject*>(0));
			}
		}
		break;
	case NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON_CONTINUAL:
		if (second->m_type == NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON)
		{
			WeaponObjectCollision* const weaponCollision = static_cast<WeaponObjectCollision*>(second->m_pListener);
			WeaponObject* const weapon = weaponCollision != 0 ? weaponCollision->m_pWeapon : 0;
			if (weapon != 0)
			{
				weapon->OnCollisionNetMessage(static_cast<WeaponObject*>(0));
			}
		}
		break;
	case NetCollidable::NET_COLLIDABLE_PHANTOM_TRIGGER:
	{
		const TriggerPhantomCollisionListener* const listener = static_cast<TriggerPhantomCollisionListener*>(first->m_pListener);
		if (listener != 0 && listener->m_pObject != 0)
		{
			if (second->m_type == NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON)
			{
				WeaponObjectCollision* const weaponCollision = static_cast<WeaponObjectCollision*>(second->m_pListener);
				WeaponObject* const weapon = weaponCollision != 0 ? weaponCollision->m_pWeapon : 0;
				if (weapon != 0)
				{
					listener->m_pObject->OnCollisionNetMessage(weapon);
				}
			}
			else if (second->m_type == NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON_CONTINUAL)
			{
				listener->m_pObject->OnCollisionNetMessage(0);
			}
		}
		break;
	}
	}
}

// A racer hit a phantom on the sender's machine: a pod is picked up, a weapon collides, a trigger
// sends its messages.
void NetCollisionManager::OnNetMessage_PhantomRacerCollision(NetMessage_RacerCollision* message)
{
	int racerIndex;
	NetCollidable::NetCollidableObject* object = 0;
	message->GetParameters(racerIndex, object);
	if (RaceHandler::m_ppCar == 0 || racerIndex < 0 || racerIndex >= RaceHandler::m_iNumCarsInRace)
	{
		return;
	}
	Racer* const racer = RaceHandler::m_ppCar[racerIndex];
	if (racer == 0 || object == 0)
	{
		return;
	}
	switch (object->m_type)
	{
	case NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON_POD:
	{
		// not in the original: the tests (only the pod's own message has a weapon)
		if (object->m_pListener == 0 || message->m_type != RaceNetMessageFactory::kMessage_RacerWeaponPodCollision)
		{
			break;
		}
		WeaponPodInstanceNode* const pod = static_cast<WeaponPodCollisionListener*>(object->m_pListener)->m_pPod;
		const NetMessage_RacerWeaponPodCollision* const podMessage = static_cast<NetMessage_RacerWeaponPodCollision*>(message);
		const unsigned __int64 high = static_cast<unsigned int>(podMessage->m_weaponCount);
		pod->OnCollisionNetMessage(racer, high << 32 | static_cast<unsigned int>(podMessage->GetWeaponType()));
		break;
	}
	case NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON:
	{
		object->m_handled = 1;
		const WeaponObjectCollision* const collision = static_cast<WeaponObjectCollision*>(object->m_pListener);
		if (collision != 0 && collision->m_pWeapon != 0)
		{
			collision->m_pWeapon->OnCollisionNetMessage(racer);
		}
		break;
	}
	case NetCollidable::NET_COLLIDABLE_PHANTOM_TRIGGER:
	{
		const TriggerPhantomCollisionListener* const listener = static_cast<TriggerPhantomCollisionListener*>(object->m_pListener);
		if (listener != 0 && listener->m_pObject != 0)  // not in the original: the tests
		{
			listener->m_pObject->SendTransformMessages(racer);
		}
		break;
	}
	}
}

// whether a message names a weapon pod; not in the original, which takes any object for one
static bool IsPod(const NetCollidable::NetCollidableObject* object)
{
	return object != 0 && object->m_type == NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON_POD && object->m_pListener != 0;
}

void NetCollisionManager::OnNetMessage_BeginWeaponPodAttract(NetMessage_RacerCollision* message)
{
	int racerIndex;
	NetCollidable::NetCollidableObject* object = 0;
	message->GetParameters(racerIndex, object);
	if (RaceHandler::m_ppCar != 0 && racerIndex >= 0 && racerIndex < RaceHandler::m_iNumCarsInRace)
	{
		Racer* const racer = RaceHandler::m_ppCar[racerIndex];
		if (racer != 0 && IsPod(object))
		{
			static_cast<WeaponPodCollisionListener*>(object->m_pListener)->m_pPod->OnBeginAttract(racer);
		}
	}
}

// The sender's pod stopped attracting.
void NetCollisionManager::OnNetMessage_EndWeaponPodAttract(NetMessage_GenericCollidable* message)
{
	NetCollidable::NetCollidableObject* const object = message->GetObject();
	if (IsPod(object))
	{
		static_cast<WeaponPodCollisionListener*>(object->m_pListener)->m_pPod->OnEndAttract();
	}
}
