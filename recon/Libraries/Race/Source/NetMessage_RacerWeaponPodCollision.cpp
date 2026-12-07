// GetWeaponType is a function that returns an int field. For this class it is what NetCollisionManager's handler reads
// from the pod-collision message.
// The destructor calls a function which only stores the SumoNet::NetMessage vtable: the non-deleting ~NetMessage.
// m_weaponType is -1 for "none"; on the wire -1 is sent as the top value of its range.
// m_weaponCount (the original's SetWeaponCount) is a value 0..10 that starts at 1; NetCollisionManager passes it
// together with m_weaponType to the weapon pod. Its meaning is not known from this file.
// Identifiers that are not from the matched symbols (GetWeaponType, m_weaponType, the k* constants) are descriptive
// guesses; that the int field is a weapon type is itself a guess from its range and from who consumes it.
#include "SlMemory/Common/SlMemory.h"
#include "NetMessage_RacerWeaponPodCollision.h"
#include "Libraries/SumoNet/SumoNet/NetInPacket.h"
#include "Libraries/SumoNet/SumoNet/NetOutPacket.h"
#include "Libraries/Race/Source/RaceNetMessageFactory.h"

namespace
{
	const int kWeaponType_None = -1;
	// m_weaponType travels as a ranged value 0..0x29; the top value stands for kWeaponType_None
	const int kNetWeaponType_None = 0x29;
	// m_weaponCount travels as a ranged value 0..10
	const int kNetField14_Max = 10;
}

NetMessage_RacerWeaponPodCollision::NetMessage_RacerWeaponPodCollision()
	: NetMessage_RacerCollision(RaceNetMessageFactory::kMessage_RacerWeaponPodCollision)
{
	m_weaponType = kWeaponType_None;
	m_weaponCount = 1;
}

void NetMessage_RacerWeaponPodCollision::Write(SumoNet::NetOutPacket& packet) const
{
	NetMessage_RacerCollision::Write(packet);

	int weaponType = m_weaponType;
	if (weaponType == kWeaponType_None)
	{
		weaponType = kNetWeaponType_None;
	}
	packet.Write(weaponType, 0, kNetWeaponType_None);
	packet.Write(m_weaponCount, 0, kNetField14_Max);
}

void NetMessage_RacerWeaponPodCollision::Read(SumoNet::NetInPacket& packet)
{
	NetMessage_RacerCollision::Read(packet);

	m_weaponType = packet.Read(0, kNetWeaponType_None);
	if (m_weaponType == kNetWeaponType_None)
	{
		m_weaponType = kWeaponType_None;
	}
	m_weaponCount = packet.Read(0, kNetField14_Max);
}

int NetMessage_RacerWeaponPodCollision::GetWeaponType() const
{
	return m_weaponType;
}

NetMessage_RacerWeaponPodCollision::~NetMessage_RacerWeaponPodCollision()
{
}

// the weapon the pod gives and how many (no addresses of their own on the PC: the same code as
// NetMessage_RacerFinished::SetReason and RacerAudio::SetServiceObject, which callers call).
void NetMessage_RacerWeaponPodCollision::SetWeaponType(unsigned int weaponType)
{
	m_weaponType = weaponType;
}

void NetMessage_RacerWeaponPodCollision::SetWeaponCount(unsigned int weaponCount)
{
	m_weaponCount = weaponCount;
}
