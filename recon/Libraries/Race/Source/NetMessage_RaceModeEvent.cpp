#include "SlMemory/Common/SlMemory.h"
#include "NetMessage_RaceModeComplex.h"
#include "NetMessage_RaceModeEvent0.h"
#include "NetMessage_RaceModeEvent1.h"
#include "NetMessage_RaceModeEvent2.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Libraries/SumoNet/SumoNet/NetInPacket.h"
#include "Libraries/SumoNet/SumoNet/NetOutPacket.h"
#include "RacerCompressedPosition.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/RacingGame/eRaceModeEvent.h"
#include "Libraries/Race/Source/RaceNetMessageFactory.h"
#include "Libraries/SumoNet/SumoNet/SumoNetFloatCompress.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// The race mode event messages: a racer id (0..10), an event (one of eleven bit flags 1<<n,
// sent as the index n in 0..11) and up to two integer parameters (0..255; the first is 0..-1
// for event 0x400 in version 1).
// The parameter and member names are descriptive; the
// base class gets its type byte as an unsigned char.
// The capture-the-chao messages. Kind 0 (a chao was dropped): the drop point (three floats,
// sent as a compressed racer position), the drop speed (at most 2, eight bits over 0..2)
// and the racer (ten bits). Kind 1 (transferred): the two racers (ten bits
// each; Read stores the second converted to a float, Write sends it converted back, while
// SetChaoTransferred and the getter move the raw word).
// The deleting destructor is defined here: it puts back the base vtable and frees through the allocator.

namespace
{
	const int kRacerMin = 0;
	const int kEventIndexMin = 0;
	const int kEventIndexMax = 11;
	const int kParameterMin = 0;
	const int kParameterMax = 255;
	const int kUnbounded = -1;

	const float kMaxDropSpeed = 2.0f;
}

void NetMessage_RaceModeEvent1::GetParameters(int& racer, int& event, int& parameter)
{
	racer = m_racer;
	event = m_event;
	parameter = m_parameter;
}

void NetMessage_RaceModeEvent0::GetParameters(int& racer, int& event)
{
	racer = m_racer;
	event = m_event;
}

NetMessage_RaceModeEvent0::NetMessage_RaceModeEvent0()
	: SumoNet::NetMessage(RaceNetMessageFactory::kMessage_RaceModeEvent0)
{
	m_racer = 0;
	m_event = 0;
}

void NetMessage_RaceModeEvent0::SetParameters(int racer, int event)
{
	m_racer = racer;
	m_event = event;
}

int NetMessage_RaceModeEvent0::ConvertEventToIndex(int event)
{
	switch (event)
	{
	case ::eRaceModeEvent_GameWon:
		return 0;
	case ::eRaceModeEvent_Mode1:
		return 1;
	case ::eRaceModeEvent_Mode2:
		return 2;
	case ::eRaceModeEvent_Mode3:
		return 3;
	case ::eRaceModeEvent_Mode4:
		return 4;
	case ::eRaceModeEvent_Mode5:
		return 5;
	case ::eRaceModeEvent_Mode6:
		return 6;
	case ::eRaceModeEvent_Mode7:
		return 7;
	case ::eRaceModeEvent_Eliminated:
		return 8;
	case ::eRaceModeEvent_GhostTouch:
		return 9;
	case ::eRaceModeEvent_Finish:
		return 10;
	default:
		break;
	}
	return 0;
}

int NetMessage_RaceModeEvent0::ConvertIndexToEvent(unsigned int index)
{
	switch (index)
	{
	case 0:
		return ::eRaceModeEvent_GameWon;
	case 1:
		return ::eRaceModeEvent_Mode1;
	case 2:
		return ::eRaceModeEvent_Mode2;
	case 3:
		return ::eRaceModeEvent_Mode3;
	case 4:
		return ::eRaceModeEvent_Mode4;
	case 5:
		return ::eRaceModeEvent_Mode5;
	case 6:
		return ::eRaceModeEvent_Mode6;
	case 7:
		return ::eRaceModeEvent_Mode7;
	case 8:
		return ::eRaceModeEvent_Eliminated;
	case 9:
		return ::eRaceModeEvent_GhostTouch;
	case 10:
		return ::eRaceModeEvent_Finish;
	default:
		return 0;
	}
}

NetMessage_RaceModeEvent1::NetMessage_RaceModeEvent1()
	: SumoNet::NetMessage(RaceNetMessageFactory::kMessage_RaceModeEvent1)
{
	m_racer = 0;
	m_event = 0;
	m_parameter = 0;
}

void NetMessage_RaceModeEvent1::Write(SumoNet::NetOutPacket& packet) const
{
	packet.Write(m_racer, kRacerMin, RaceHandler::kMaxRacers);
	packet.Write(NetMessage_RaceModeEvent0::ConvertEventToIndex(m_event), kEventIndexMin, kEventIndexMax);
	if (m_event != ::eRaceModeEvent_Finish)
	{
		packet.Write(m_parameter, kParameterMin, kParameterMax);
		return;
	}
	packet.Write(m_parameter, kParameterMin, kUnbounded);
}

void NetMessage_RaceModeEvent1::Read(SumoNet::NetInPacket& packet)
{
	m_racer = packet.Read(kRacerMin, RaceHandler::kMaxRacers);
	m_event = NetMessage_RaceModeEvent0::ConvertIndexToEvent(packet.Read(kEventIndexMin, kEventIndexMax));
	if (m_event != ::eRaceModeEvent_Finish)
	{
		m_parameter = packet.Read(kParameterMin, kParameterMax);
		return;
	}
	m_parameter = packet.Read(kParameterMin, kUnbounded);
}

void NetMessage_RaceModeEvent1::SetParameters(int racer, int event, int parameter)
{
	m_racer = racer;
	m_event = event;
	m_parameter = parameter;
}

NetMessage_RaceModeEvent2::NetMessage_RaceModeEvent2()
	: SumoNet::NetMessage(RaceNetMessageFactory::kMessage_RaceModeEvent2)
{
	m_racer = 0;
	m_event = 0;
	m_first = 0;
	m_second = 0;
}

void NetMessage_RaceModeEvent2::Write(SumoNet::NetOutPacket& packet) const
{
	packet.Write(m_racer, kRacerMin, RaceHandler::kMaxRacers);
	packet.Write(NetMessage_RaceModeEvent0::ConvertEventToIndex(m_event), kEventIndexMin, kEventIndexMax);
	packet.Write(m_first, kParameterMin, kParameterMax);
	packet.Write(m_second, kParameterMin, kParameterMax);
}

void NetMessage_RaceModeEvent2::Read(SumoNet::NetInPacket& packet)
{
	m_racer = packet.Read(kRacerMin, RaceHandler::kMaxRacers);
	m_event = NetMessage_RaceModeEvent0::ConvertIndexToEvent(packet.Read(kEventIndexMin, kEventIndexMax));
	m_first = packet.Read(kParameterMin, kParameterMax);
	m_second = packet.Read(kParameterMin, kParameterMax);
}

void NetMessage_RaceModeEvent2::SetParameters(int racer, int event, int first, int second)
{
	m_racer = racer;
	m_event = event;
	m_first = first;
	m_second = second;
}

void NetMessage_RaceModeEvent2::GetParameters(int& racer, int& event, int& first, int& second)
{
	racer = m_racer;
	event = m_event;
	first = m_first;
	second = m_second;
}

NetMessage_RaceModeComplex::NetMessage_RaceModeComplex()
	: SumoNet::NetMessage(RaceNetMessageFactory::kMessage_RaceModeComplex)
{
	m_kind = kComplex_Created;
}

void NetMessage_RaceModeComplex::Write(SumoNet::NetOutPacket& packet) const
{
	packet.Write(m_kind, 0, 3);
	switch (m_kind)
	{
	case kComplex_ChaoDropped:
	{
		RacerCompressedPosition position(0);
		SlSimdMath::SlVector4 point;
		SlSimdMath::SlVec(m_dropPoint[0], m_dropPoint[1], m_dropPoint[2], 0.0f).Store(point);
		position.SetVector(point);
		position.Write(packet);
		packet.Write(SumoNet::NetFloatCompress(8, m_speed, 0.0f, kMaxDropSpeed), 8);
		packet.Write(m_racer, 0, RaceHandler::kMaxRacers);
		break;
	}
	case kComplex_ChaoTransferred:
	{
		packet.Write(m_racer, 0, RaceHandler::kMaxRacers);
		packet.Write(m_toRacer, 0, RaceHandler::kMaxRacers);          // an integer for this kind
		break;
	}
	}
}

void NetMessage_RaceModeComplex::Read(SumoNet::NetInPacket& packet)
{
	const int kind = packet.Read(0, 3);
	m_kind = kind;
	switch (kind)
	{
	case kComplex_ChaoDropped:
	{
		RacerCompressedPosition position(0);
		position.Read(packet);
		const SlSimdMath::SlVector4 point = position.GetVector();
		m_dropPoint[0] = point.X();
		m_dropPoint[1] = point.Y();
		m_dropPoint[2] = point.Z();
		m_speed = SumoNet::NetFloatDecompress(8, static_cast<unsigned int>(packet.Read(8)), 0.0f, kMaxDropSpeed);
		m_racer = packet.Read(0, RaceHandler::kMaxRacers);
		break;
	}
	case kComplex_ChaoTransferred:
	{
		m_racer = packet.Read(0, RaceHandler::kMaxRacers);
		m_toRacer = packet.Read(0, RaceHandler::kMaxRacers);          // an integer for this kind
		break;
	}
	}
}

void NetMessage_RaceModeComplex::SetChaoDropped(const SlSimdMath::SlVector4& point, float speed, int racer)
{
	m_kind = kComplex_ChaoDropped;
	m_dropPoint[0] = point.X();
	m_dropPoint[1] = point.Y();
	m_dropPoint[2] = point.Z();
	m_racer = racer;
	if (2.0 < speed)
	{
		speed = 2.0f;
	}
	m_speed = speed;
}

void NetMessage_RaceModeComplex::GetChaoDropped(SlSimdMath::SlVector4& point, float& speed, int& racer) const
{
	SlSimdMath::SlVec(m_dropPoint[0], m_dropPoint[1], m_dropPoint[2], 0.0f).Store(point);
	speed = m_speed;
	racer = m_racer;
}

void NetMessage_RaceModeComplex::SetChaoTransferred(int from, int to)
{
	m_kind = kComplex_ChaoTransferred;
	m_racer = from;
	m_toRacer = to;
}

NetMessage_RaceModeComplex::~NetMessage_RaceModeComplex()
{
}

void NetMessage_RaceModeComplex::GetChaoTransferred(int& from, int& to) const
{
	from = m_racer;
	to = m_toRacer;
}

NetMessage_RaceModeEvent0::~NetMessage_RaceModeEvent0()
{
}

NetMessage_RaceModeEvent1::~NetMessage_RaceModeEvent1()
{
}

NetMessage_RaceModeEvent2::~NetMessage_RaceModeEvent2()
{
}

void NetMessage_RaceModeEvent0::Write(SumoNet::NetOutPacket& packet) const
{
	packet.Write(m_racer, kRacerMin, RaceHandler::kMaxRacers);
	packet.Write(ConvertEventToIndex(m_event), kEventIndexMin, kEventIndexMax);
}

void NetMessage_RaceModeEvent0::Read(SumoNet::NetInPacket& packet)
{
	m_racer = packet.Read(kRacerMin, RaceHandler::kMaxRacers);
	m_event = ConvertIndexToEvent(packet.Read(kEventIndexMin, kEventIndexMax));
}
