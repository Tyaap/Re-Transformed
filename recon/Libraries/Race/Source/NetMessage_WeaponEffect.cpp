#include "SlMemory/Common/SlMemory.h"
#include "NetMessage_WeaponEffect.h"
#include "SlMaths/Common/SlSimd.h"
#include "Libraries/SumoNet/SumoNet/NetInPacket.h"
#include "Libraries/SumoNet/SumoNet/NetOutPacket.h"
#include "RaceNetMessageFactory.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"

namespace
{
	// bits per component of the two compressed vectors
	const unsigned int kVectorBits = 16;
}

NetMessage_WeaponEffect::NetMessage_WeaponEffect()
	: SumoNet::NetMessage(RaceNetMessageFactory::kMessage_WeaponEffect)
	, m_racerIndex(0)
	, m_variant(1)
	, m_position(-500.0f, 500.0f, kVectorBits)
	, m_velocity(-10.0f, 10.0f, kVectorBits)
	, m_effectFlag(0)
	, m_severity(-1)
{
	m_position.Initialise();
	m_velocity.Initialise();
}

void NetMessage_WeaponEffect::Write(SumoNet::NetOutPacket& packet) const
{
	packet.Write(m_racerIndex, 0, RaceHandler::kMaxRacers);
	packet.Write(m_variant, 0, 1);
	packet.WriteBool(m_effectFlag == 1);
	packet.Write(m_severity, 0, 2);
	m_position.Write(packet);
	m_velocity.Write(packet);
}

void NetMessage_WeaponEffect::Read(SumoNet::NetInPacket& packet)
{
	m_racerIndex = packet.Read(0, RaceHandler::kMaxRacers);
	m_variant = packet.Read(0, 1);
	m_effectFlag = packet.ReadBool();
	m_severity = packet.Read(0, 2);
	m_position.Read(packet);
	m_velocity.Read(packet);
}

NetMessage_WeaponEffect::~NetMessage_WeaponEffect()
{
}

int NetMessage_WeaponEffect::GetRacerIndex()
{
	return m_racerIndex;
}

void NetMessage_WeaponEffect::GetEffectParameters(status_type& type, SlSimdMath::SlVector4& position,
	SlSimdMath::SlVector4& velocity, unsigned int& effectFlag,
	SlowdownSeverity& severity)
{
	type = status_None;
	position = m_position.GetVector();
	velocity = m_velocity.GetVector();
	effectFlag = m_effectFlag;
	severity.m_value = static_cast<unsigned int>(m_severity);
}
