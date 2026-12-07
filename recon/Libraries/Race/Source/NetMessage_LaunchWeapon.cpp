#include "NetCompressedVector.h"
#include "NetMessage_LaunchWeapon.h"
#include "RacerCompressedPosition.h"
#include "Libraries/Race/Source/RacingGame/WeaponLaunchProperties.h"
#include "Libraries/SumoNet/SumoNet/NetInPacket.h"
#include "Libraries/SumoNet/SumoNet/NetOutPacket.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include <new>
#include "Libraries/Race/Source/NetVecCompress.h"
#include "Libraries/Race/Source/RaceNetMessageFactory.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// The message that tells the other machines a weapon was launched: weapon type (0..54), surface
// (0..3), the target racer (0..9) and the launcher (0..10), a flag, a compressed direction (24
// bits), the launch position, the setup index (4 bits), the two ids that may be -1 (stored as
// 10 / 0x37), a second direction and two vectors, the target position and further ids.
//
// The generated class has no member names for these
// (raw reads by offset); the k* constants are the field bit widths and "none" markers.

namespace
{
	const int kWeaponMax = 0x36;
	const int kSurfaceMax = 3;
	const int kTargetMax = 9;
	const int kLauncherMax = 10;
	const int kNone10 = 10;
	const int kNone37 = 0x37;
	// Guessed: the names.
	enum
	{
		kBits_Flag = 1,
		kBits_Direction = 0x18,
		kBits_Setup = 4,
		kBits_Large = 0x20,
		kBits_Id = 10
	};

	const unsigned int kPropsFlag_Network = 4;
}
// The message (id 1): no weapon, no ids (-1), the two compressed directions (+-20 in 9 bits and
// +-80 in 10 bits), two compressed positions and ten as the second target
//.

NetMessage_LaunchWeapon::NetMessage_LaunchWeapon()
	: SumoNet::NetMessage(RaceNetMessageFactory::kMessage_LaunchWeapon), m_type(0), m_surface(0), m_racer(0), m_alternate(0), m_position(0), m_flags(0),
	m_targetIndex(-1), m_target(-1), m_vectorA(-20.0f, 20.0f, 9), m_vectorB(-80.0f, 80.0f, 10), m_targetPosition(0),
	m_other(10)
{
	m_ids[0] = 0;
	m_ids[1] = 1;
	m_ids[2] = 0;
	m_ids[3] = 0;
}

void NetMessage_LaunchWeapon::Write(SumoNet::NetOutPacket& packet) const
{
	packet.Write(m_type, 0, kWeaponMax);
	packet.Write(m_surface, 0, kSurfaceMax);
	packet.Write(m_racer, 0, kTargetMax);
	packet.Write(m_launcher, 0, kLauncherMax);
	packet.Write(m_alternate, kBits_Flag);
	packet.Write(m_direction, kBits_Direction);
	m_position.Write(packet);
	packet.Write(m_flags, kBits_Setup);

	int value = m_targetIndex;
	if (value == -1)
	{
		value = kNone10;
	}
	packet.Write(value, 0, kLauncherMax);

	value = m_target;
	if (value == -1)
	{
		value = kNone10;
	}
	packet.Write(value, 0, kLauncherMax);

	packet.Write(m_direction2, kBits_Direction);
	m_vectorA.Write(packet);
	m_vectorB.Write(packet);
	m_targetPosition.Write(packet);
	packet.Write(m_other, 0, kLauncherMax);

	value = m_ids[0];
	if (value == -1)
	{
		value = kNone37;
	}
	packet.Write(value, 0, kNone37);

	packet.Write(m_ids[1], 0, kLauncherMax);
	packet.Write(m_ids[2], kBits_Large);
	packet.Write(m_ids[3], kBits_Id);
}

void NetMessage_LaunchWeapon::Read(SumoNet::NetInPacket& packet)
{
	m_type = packet.Read(0, kWeaponMax);
	m_surface = packet.Read(0, kSurfaceMax);
	m_racer = packet.Read(0, kTargetMax);
	m_launcher = packet.Read(0, kLauncherMax);
	m_alternate = packet.Read(kBits_Flag);
	m_direction = packet.Read(kBits_Direction);
	m_position.Read(packet);
	m_flags = packet.Read(kBits_Setup);

	int value = packet.Read(0, kLauncherMax);
	if (value == kNone10)
	{
		value = -1;
	}
	m_targetIndex = value;

	value = packet.Read(0, kLauncherMax);
	if (value == kNone10)
	{
		value = -1;
	}
	m_target = value;

	m_direction2 = packet.Read(kBits_Direction);
	m_vectorA.Read(packet);
	m_vectorB.Read(packet);
	m_targetPosition.Read(packet);
	m_other = packet.Read(0, kLauncherMax);

	value = packet.Read(0, kNone37);
	if (value == kNone37)
	{
		value = -1;
	}
	m_ids[0] = value;

	m_ids[1] = packet.Read(0, kLauncherMax);
	m_ids[2] = packet.Read(kBits_Large);
	m_ids[3] = packet.Read(kBits_Id);
}

void NetMessage_LaunchWeapon::SetParameters(const WeaponLaunchProperties* props)
{
	m_racer = 0;
	if (props->m_pRacer != 0)
	{
		m_racer = props->m_pRacer->m_index;
	}
	m_type = props->m_type;
	m_surface = props->m_surface;
	m_launcher = props->m_launcher;
	Net3DVectorCompress(kBits_Direction, props->m_direction, m_direction);
	m_alternate = props->m_alternate;
	m_position.SetVector(props->m_position);
	m_flags = props->m_flags;
	m_targetIndex = props->m_targetIndex;
	Net3DVectorCompress(kBits_Direction, props->m_direction2, m_direction2);
	m_vectorA.SetVector(props->m_vectorA);
	m_vectorB.SetVector(props->m_vectorB);
	m_targetPosition.SetVector(props->m_targetPosition);
	if (props->m_pTarget != 0)
	{
		m_target = props->m_pTarget->m_index;
	}
	const Racer* const other = props->m_pOther;
	m_other = other == 0 ? kNone10 : other->m_index;
	m_ids[0] = props->m_variant;
	m_ids[1] = props->m_shots;
	m_ids[2] = props->m_launchGroup;
	m_ids[3] = props->m_ignoreMask;
}

void NetMessage_LaunchWeapon::GetParameters(WeaponLaunchProperties* props)
{
	props->m_type = static_cast<WeaponType>(m_type);
	props->m_surface = static_cast<WeaponSurfaceTypes>(m_surface);
	props->m_launcher = m_launcher;
	Net3DVectorDecompress(kBits_Direction, m_direction, props->m_direction);
	props->m_alternate = m_alternate;
	props->m_position = m_position.GetVector();
	const unsigned int flags = m_flags;
	props->m_flags = flags;
	props->m_pRacer = (flags & kPropsFlag_Network) == 0 ? RaceHandler::GetCar(m_racer) : 0;
	props->m_targetIndex = m_targetIndex;
	Net3DVectorDecompress(kBits_Direction, m_direction2, props->m_direction2);
	props->m_vectorA = m_vectorA.GetVector();
	props->m_targetPosition = m_targetPosition.GetVector();
	props->m_vectorB = m_vectorB.GetVector();
	props->m_pTarget = RaceHandler::GetCar(m_target);
	const int other = m_other;
	props->m_pOther = other == kNone10 ? 0 : RaceHandler::GetCar(other);
	props->m_variant = m_ids[0];
	props->m_shots = m_ids[1];
	props->m_launchGroup = m_ids[2];
	props->m_ignoreMask = m_ids[3];
}

// the compressed members destroyed, last first
NetMessage_LaunchWeapon::~NetMessage_LaunchWeapon()
{
}
