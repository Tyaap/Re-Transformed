#include "NetworkMethodLinear.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlQuaternionSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/NetCompressedVector.h"
#include "Libraries/Race/Source/RacerCompressedPosition.h"
#include "Libraries/Race/Source/RacerNetworkService.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Libraries/SumoNet/SumoNet/NetInPacket.h"
#include "NetPacketObject.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlQuaternion.h"
#include <new>
#include <math.h>
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/SumoNet/SumoNet/NetOutPacket.h"
#include "Libraries/Race/Source/NetworkLogFileEvent.h"
#include "Libraries/Race/Source/NetVecCompress.h"
#include "Libraries/SumoNet/SumoNet/SumoNetHelpers.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace SumoNet { class NetMatchPeer; }

namespace
{
	const unsigned int kTimeBits = 0xD;
}

void NetworkMethodLinear::ReadPacket(SumoNet::NetInPacket& packet, SumoNet::NetMatchPeer*, bool)
{
	const unsigned int now = m_pService->GetUIntTime();
	const int sent = packet.Read(kTimeBits);
	m_time = static_cast<unsigned int>(SumoNet::LoopingNumbersSubtract(sent, static_cast<int>(now & 0x1FFF), kTimeBits)) + now;
	if (!packet.ReadBool())
	{
		NetReadObject(packet, m_position);
	}
	else
	{
		m_compressedPosition.Read(packet);
		m_position = m_compressedPosition.GetVector();
	}
	const int orientation = packet.Read(kOrientationBits);
	NetQuaternionDecompress(kOrientationBits, orientation, SlSimdMath::SlQuaternion::At(m_orientation));
	m_compressedVelocity.Read(packet);
	m_velocity = m_compressedVelocity.GetVector();
}

int NetworkMethodLinear::GetPacketDataSize()
{
	const int velocity = m_compressedVelocity.GetBitSize();
	return velocity + 0x2B + m_compressedPosition.GetPacketSize();
}

int NetworkMethodLinear::IsValidData()
{
	return 0u < m_time;
}

// the destructor: the compressed velocity and position members go, then the base
NetworkMethodLinear::~NetworkMethodLinear()
{
}

void NetworkMethodLinear::UpdateRemote(float dt)
{
	using namespace SlSimdMath;
	if (!IsValidData())
	{
		return;
	}
	SlVector4 step = SlVec::Splat(dt);
	const SlVector4 at = SlVec(m_pRacer->GetPhysicsBody()->m_shapeTransform.row[3]);
	SlVector4 offset = SlVec(m_position);
	const int elapsed = static_cast<int>(m_pService->GetUIntTime() - m_time);
	if (elapsed != 0)
	{
		offset = SlVec::Splat(static_cast<float>(elapsed)) * SlVec(m_velocity) * SlVec(step) + SlVec(offset);
	}
	offset = SlSimdMath::SlVec(offset) - SlSimdMath::SlVec(at);
	if (400.0 < Dot3(SlSimdMath::SlVec(offset), SlSimdMath::SlVec(offset)).X())
	{
		RaceNetDebugPrintf("To target: %f\n", static_cast<double>(Sqrt(Dot3(SlSimdMath::SlVec(offset), SlSimdMath::SlVec(offset))).X()));
		const SlVec velocity = SlVec(m_pRacer->GetPhysicsBody()->m_velocity.m_linear);
		RaceNetDebugPrintf("Lin vel: %f\n", static_cast<double>(Sqrt(Dot3(velocity, velocity)).X()));
		RaceNetDebugPrintf("WARNING: Snapping racer %i position.\n", m_pRacer->m_index);
		SlVector4 q;
		q = SlVec(m_orientation.X(), m_orientation.Y(), m_orientation.Z(), m_orientation.W());
		SlVec r0, r1, r2;
		QuaternionRows(q, r0, r1, r2);
		SlMatrix4A rows;
		r0.Store(rows.r0);
		r1.Store(rows.r1);
		r2.Store(rows.r2);
		m_pRacer->GetPhysicsBody();
		SlMatrix4A m;
		m.r0 = rows.r0;
		m.r1 = rows.r1;
		m.r2 = rows.r2;
		m.r3 = m_position;
		m_pRacer->GetPhysicsBody()->SetWorldTransform(m.AsMatrix4());
		m_pRacer->GetPhysicsBody()->SetLinearVelocity(m_velocity);
		ResetMethod();
		return;
	}
	step = SlVec(offset) / SlVec(step) - SlVec(m_pRacer->GetPhysicsBody()->m_velocity.m_linear);
	SlVector4 blended = SlVec(_mm_set_ss(0.1f));
	blended = SplatX(SlVec(blended)) * SlVec(step) + SlVec(m_pRacer->GetPhysicsBody()->m_velocity.m_linear);
	SlBody* const body = m_pRacer->GetPhysicsBody();
	body->SetLinearVelocity(blended);

	// 40% of the way to the received orientation
	const SlSimdMath::SlMatrix4& rotation = m_pRacer->GetPhysicsBody()->m_shapeTransform;
	const float m00 = rotation.row[0].X();
	const float m01 = rotation.row[0].Y();
	const float m02 = rotation.row[0].Z();
	const float m10 = rotation.row[1].X();
	const float m11 = rotation.row[1].Y();
	const float m12 = rotation.row[1].Z();
	const float m20 = rotation.row[2].X();
	const float m21 = rotation.row[2].Y();
	const float m22 = rotation.row[2].Z();
	float x, y, z, w;
	const float trace = m22 + m00 + m11;
	if (0.0f < trace)
	{
		const float root = static_cast<float>(sqrt(trace + 1.0f));
		const float k = 0.5f / root;
		x = k * (m12 - m21);
		y = (m20 - m02) * k;
		z = (m01 - m10) * k;
		w = 0.5f * root;
	}
	else if (m11 < m00 && m22 < m00)
	{
		const float root = static_cast<float>(sqrt(((m00 + 1.0f) - m11) - m22));
		const float k = 0.5f / root;
		x = root * 0.5f;
		y = k * (m10 + m01);
		z = (m02 + m20) * k;
		w = (m12 - m21) * k;
	}
	else if (m11 > m22)
	{
		const float root = static_cast<float>(sqrt(((m11 + 1.0f) - m00) - m22));
		const float k = 0.5f / root;
		x = k * (m10 + m01);
		y = root * 0.5f;
		z = (m21 + m12) * k;
		w = (m20 - m02) * k;
	}
	else
	{
		const float root = static_cast<float>(sqrt(((m22 + 1.0f) - m00) - m11));
		const float k = 0.5f / root;
		x = k * (m02 + m20);
		y = (m21 + m12) * k;
		z = root * 0.5f;
		w = (m01 - m10) * k;
	}
	SlVec q = SlVec(x, y, z, w);
	const SlVec target = SlVec(m_orientation);
	float cosine = Dot4(q, target).X();
	if (cosine < 0.0f)
	{
		cosine = -cosine;
		q = SlVec::Zero() - q;
	}
	float fromWeight;
	float toWeight;
	if (cosine < kSlerpLimit)
	{
		const float angle = acosf(cosine);
		const float inverse = 1.0f / sinf(angle);
		fromWeight = sinf(static_cast<float>(angle * (1.0 - 0.4f))) * inverse;
		toWeight = sinf(static_cast<float>(angle * 0.4f)) * inverse;
	}
	else
	{
		fromWeight = 0.6f;
		toWeight = 0.4f;
	}
	const SlVector4 r = SlVec::Splat(fromWeight) * q + SlVec::Splat(toWeight) * target;
	SlVec r0, r1, r2;
	QuaternionRows(r, r0, r1, r2);
	SlMatrix4A rows;
	r0.Store(rows.r0);
	r1.Store(rows.r1);
	r2.Store(rows.r2);
	const SlMatrix4& current = m_pRacer->GetPhysicsBody()->m_worldTransform;
	SlMatrix4A m;
	m.r0 = current.row[0];
	m.r1 = current.row[1];
	m.r2 = current.row[2];
	m.r3 = current.row[3];
	m.r0 = rows.r0;
	m.r1 = rows.r1;
	m.r2 = rows.r2;
	m_pRacer->GetPhysicsBody()->SetWorldTransform(m.AsMatrix4());
}

void NetworkMethodLinear::UpdateLocal(float)
{
}

// WritePacket: the low 13 bits of the service's time, the body's position (compressed relative
// to the racer's current waypoint or to the world when that fits, else raw with a warning), the
// orientation of the body's matrix in 29 bits and its velocity compressed.
void NetworkMethodLinear::WritePacket(SumoNet::NetOutPacket& packet)
{
	const unsigned int now = m_pService->GetUIntTime();
	const SlSimdMath::SlVector4& position = m_pRacer->GetPhysicsBody()->m_shapeTransform.row[3];
	SlSimdMath::SlVector4 q;
	{
		// the body's orientation as a quaternion (x, y, z, w)
		const SlSimdMath::SlMatrix4& matrix = m_pRacer->GetPhysicsBody()->m_worldTransform;
		const float row0[3] = { matrix.row[0].X(), matrix.row[0].Y(), matrix.row[0].Z() };
		const float row1[3] = { matrix.row[1].X(), matrix.row[1].Y(), matrix.row[1].Z() };
		const float row2[3] = { matrix.row[2].X(), matrix.row[2].Y(), matrix.row[2].Z() };
		float x, y, z, w;
		const float trace = row1[1] + row0[0] + row2[2];
		if (trace > 0.0f)
		{
			const float root = sqrtf(trace + 1.0f);
			const float k = 0.5f / root;
			x = k * (row1[2] - row2[1]);
			y = (row2[0] - row0[2]) * k;
			z = (row0[1] - row1[0]) * k;
			w = root * 0.5f;
		}
		else if (row0[0] > row1[1] && row0[0] > row2[2])
		{
			const float root = sqrtf(((row0[0] + 1.0f) - row1[1]) - row2[2]);
			const float k = 0.5f / root;
			x = root * 0.5f;
			y = k * (row1[0] + row0[1]);
			z = (row0[2] + row2[0]) * k;
			w = (row1[2] - row2[1]) * k;
		}
		else if (row1[1] > row2[2])
		{
			const float root = sqrtf(((row1[1] + 1.0f) - row0[0]) - row2[2]);
			const float k = 0.5f / root;
			x = k * (row1[0] + row0[1]);
			y = root * 0.5f;
			z = (row2[1] + row1[2]) * k;
			w = (row2[0] - row0[2]) * k;
		}
		else
		{
			const float root = sqrtf(((row2[2] + 1.0f) - row0[0]) - row1[1]);
			const float k = 0.5f / root;
			x = k * (row0[2] + row2[0]);
			y = (row2[1] + row1[2]) * k;
			z = root * 0.5f;
			w = (row0[1] - row1[0]) * k;
		}
		SlSimdMath::SlVec(x, y, z, w).Store(q);
	}
	const SlSimdMath::SlVector4& velocity = m_pRacer->GetPhysicsBody()->m_velocity.m_linear;
	const int waypoint = m_pRacer->m_lineTracker.m_location.GetWaypointIndex();
	const bool packed = m_compressedPosition.SetVector(position, static_cast<unsigned int>(waypoint));
	packet.Write(now & 0x1FFF, kTimeBits);
	if (packed)
	{
		packet.WriteBool(true);
		m_compressedPosition.Write(packet);
	}
	else
	{
		RaceNetDebugPrintf("WARNING: Position out of compression range so sending uncompressed.\n");
		packet.WriteBool(false);
		NetWriteObject(packet, position);
	}
	int orientation;
	NetQuaternionCompress(kOrientationBits, SlSimdMath::SlQuaternion::At(q), orientation);
	packet.Write(static_cast<unsigned int>(orientation), kOrientationBits);
	m_compressedVelocity.SetVector(velocity);
	m_compressedVelocity.Write(packet);
}

void NetworkMethodLinear::ResetMethod()
{
	SlSimdMath::SlVec::Zero().Store(m_position);
	SlSimdMath::SlVec::Zero().Store(m_velocity);
	m_time = 0;
	SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 1.0f).Store(m_orientation);
}

NetworkMethodLinear::NetworkMethodLinear(Racer* racer, RacerNetworkService* service) : NetworkMethodBase(racer, service), m_compressedPosition(0),
m_compressedVelocity(-200.0f, 200.0f, 0xC)
{
	SlSimdMath::SlVec::Zero().Store(m_position);
	SlSimdMath::SlVec::Zero().Store(m_velocity);
	m_time = 0;
	SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 1.0f).Store(m_orientation);
}
