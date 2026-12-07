#include "Libraries/Race/Source/InterpolatePosition.h"
#include "NetworkMethodLinearNew.h"
#include "Libraries/SumoNet/SumoNet/NetInPacket.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <new>
#include <math.h>
#include "Libraries/Race/Source/Racer.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "Libraries/Race/Source/RacerNetworkService.h"
#include "Libraries/SumoNet/SumoNet/NetOutPacket.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlQuaternionSimd.h"
#include "Libraries/Race/Source/NetworkLogFileEvent.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace SumoNet { class NetMatchPeer; }

// The network movement method of a remote racer: an interpolated position and the number of packets
// received; its data is valid from the second packet on. A packet carries 0x100 bytes of method data.

namespace
{
	const int kPacketDataSize = 0x100;
	const int kPacketsForValidData = 2;

	const float kTurnFraction = 0.1f;   // of the way to the received orientation each update
}

// UpdateRemote (with data): the interpolator's position for the service's time (converged) is the
// prediction (a component that is not finite is logged). Over 30 m from the body's position the
// car is snapped there (logged), keeping its rotation; otherwise the body takes the velocity that
// reaches the prediction this frame (waking it as SetLinearVelocity does). Its orientation then
// turns a tenth of the way (slerp) towards the received one, its world position kept, and
// both positions are logged.

// ReadPacket: a time stamp, a position (three floats) and the orientation (m_remoteOrientation, a quaternion);
// the position goes to the interpolator and the packet is counted.
void NetworkMethodLinearNew::ReadPacket(SumoNet::NetInPacket& packet, SumoNet::NetMatchPeer*, bool)
{
	SlSimdMath::SlVector4 position;
	position = g_SlVector4_Origin;
	unsigned int time;
	float xyz[3];
	packet.ReadBytes(reinterpret_cast<unsigned char*>(&time), 4);
	packet.ReadBytes(reinterpret_cast<unsigned char*>(xyz), 0xC);
	position.X() = xyz[0];
	position.Y() = xyz[1];
	position.Z() = xyz[2];
	packet.ReadBytes(reinterpret_cast<unsigned char*>(&m_remoteOrientation), 0x10);
	m_interpolation.PushBackPosition(time, position);
	++m_packetsReceived;
}

int NetworkMethodLinearNew::GetPacketDataSize()
{
	return kPacketDataSize;
}

int NetworkMethodLinearNew::IsValidData()
{
	return static_cast<unsigned int>(m_packetsReceived) >= static_cast<unsigned int>(kPacketsForValidData);
}

void NetworkMethodLinearNew::ResetMethod()
{
	m_interpolation.Reset();
	m_packetsReceived = 0;
}

NetworkMethodLinearNew::NetworkMethodLinearNew(Racer* racer, RacerNetworkService* service) : NetworkMethodBase(racer, service)
{
	m_packetsReceived = 0;
}

// The linear method's destructor drops its position interpolator; the base method's
// destructor runs after it.
NetworkMethodLinearNew::~NetworkMethodLinearNew()
{
}

namespace
{
	// a float's exponent all ones (infinite or not a number), tested on its bits
	// kept: the original's debug float test.
	inline bool IsBadFloat(float value)
	{
		union
		{
			float f;
			unsigned int u;
		} bits;
		bits.f = value;
		return (bits.u & 0x7FFF0000) >= 0x7F800000;
	}
}

void NetworkMethodLinearNew::UpdateRemote(float dt)
{
	using namespace SlSimdMath;
	if (!IsValidData())
	{
		return;
	}
	const SlVector4 step = SlVec::Splat(dt);
	const unsigned int time = m_pService->GetUIntTime();
	const SlVector4 position = SlVec(m_pRacer->GetPhysicsBody()->m_shapeTransform.row[3]);
	SlVector4 predicted;
	m_interpolation.GetPosition(&predicted, time, true);
	if (IsBadFloat(predicted.X()) || IsBadFloat(predicted.Y()) || IsBadFloat(predicted.Z()) || IsBadFloat(predicted.W()))
	{
		RaceNetDebugPrintf("ERROR IN FLOAT\n");
	}
	const SlVector4 offset = SlVec(predicted) - SlVec(position);
	if (30.0 < Sqrt(Dot3(SlSimdMath::SlVec(offset), SlSimdMath::SlVec(offset))).X())
	{
		RaceNetDebugPrintf("Warning: Snapping racer %d position!\n", m_pRacer->m_index);
		const SlMatrix4& world = m_pRacer->GetPhysicsBody()->m_worldTransform;
		SlMatrix4A m;
		m.r0 = world.row[0];
		m.r1 = world.row[1];
		m.r2 = world.row[2];
		m.r3 = SlVec(predicted);
		m_pRacer->GetPhysicsBody()->SetWorldTransform(m.AsMatrix4());
	}
	else
	{
		SlBody* const body = m_pRacer->GetPhysicsBody();
		body->SetLinearVelocity(SlSimdMath::SlVector4((((SlSimdMath::SlVec(offset) + SlSimdMath::SlVec(position)) - SlSimdMath::SlVec(position)) / SlSimdMath::SlVec(step))));
	}

	// a tenth of the way to the received orientation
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
	const SlVec target = SlVec(m_remoteOrientation);
	float cosine = Dot4(target, q).X();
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
		fromWeight = sinf(angle * (1.0f - kTurnFraction)) * inverse;
		toWeight = sinf(static_cast<float>(angle * kTurnFraction)) * inverse;
	}
	else
	{
		fromWeight = 0.9f;
		toWeight = 0.1f;
	}
	const SlVector4 r = SlVec::Splat(toWeight) * target + SlVec::Splat(fromWeight) * q;
	SlVec r0, r1, r2;
	QuaternionRows(r, r0, r1, r2);
	SlMatrix4A rows;
	r0.Store(rows.r0);
	r1.Store(rows.r1);
	r2.Store(rows.r2);
	SlMatrix4A m;
	m.r3 = m_pRacer->GetPhysicsBody()->m_worldTransform.row[3];
	m.r0 = rows.r0;
	m.r1 = rows.r1;
	m.r2 = rows.r2;
	m_pRacer->GetPhysicsBody()->SetWorldTransform(m.AsMatrix4());
	RaceNetDebugPrintf("POS: %f, %f, %f, %f\n", static_cast<double>(position.X()), static_cast<double>(position.Y()),
		static_cast<double>(position.Z()), static_cast<double>(position.W()));
	RaceNetDebugPrintf("PRED: %f, %f, %f, %f\n", static_cast<double>(predicted.X()), static_cast<double>(predicted.Y()),
		static_cast<double>(predicted.Z()), static_cast<double>(predicted.W()));
}

void NetworkMethodLinearNew::UpdateLocal(float)
{
}

// 0x008A9F60 (folded on PC with the other one-call slot forwarders): starting the method is a reset
void NetworkMethodLinearNew::Init()
{
	ResetMethod();
}

// WritePacket: the service's time stamp, the body's position (the shape transform's origin) and
// its orientation as a quaternion (x, y, z, w) taken from the world transform's rotation rows
// by the usual largest-diagonal method.

void NetworkMethodLinearNew::WritePacket(SumoNet::NetOutPacket& packet)
{
	unsigned int time = m_pService->GetUIntTime();
	const SlSimdMath::SlMatrix4& rotation = m_pRacer->GetPhysicsBody()->m_worldTransform;
	const float m00 = rotation.row[0].X();
	const float m01 = rotation.row[0].Y();
	const float m02 = rotation.row[0].Z();
	const float m10 = rotation.row[1].X();
	const float m11 = rotation.row[1].Y();
	const float m12 = rotation.row[1].Z();
	const float m20 = rotation.row[2].X();
	const float m21 = rotation.row[2].Y();
	const float m22 = rotation.row[2].Z();
	float quaternion[4];
	const float trace = m22 + m00 + m11;
	if (trace > 0.0f)
	{
		const float s = static_cast<float>(sqrt(trace + 1.0f));
		const float r = 0.5f / s;
		quaternion[0] = r * (m12 - m21);
		quaternion[1] = (m20 - m02) * r;
		quaternion[2] = (m01 - m10) * r;
		quaternion[3] = 0.5f * s;
	}
	else if (m11 < m00 && m22 < m00)
	{
		const float s = static_cast<float>(sqrt(((m00 + 1.0f) - m11) - m22));
		const float r = 0.5f / s;
		quaternion[0] = s * 0.5f;
		quaternion[1] = r * (m10 + m01);
		quaternion[2] = (m02 + m20) * r;
		quaternion[3] = (m12 - m21) * r;
	}
	else if (m11 > m22)
	{
		const float s = static_cast<float>(sqrt(((m11 + 1.0f) - m00) - m22));
		const float r = 0.5f / s;
		quaternion[0] = r * (m10 + m01);
		quaternion[1] = s * 0.5f;
		quaternion[2] = (m21 + m12) * r;
		quaternion[3] = (m20 - m02) * r;
	}
	else
	{
		const float s = static_cast<float>(sqrt(((m22 + 1.0f) - m00) - m11));
		const float r = 0.5f / s;
		quaternion[0] = r * (m02 + m20);
		quaternion[1] = (m21 + m12) * r;
		quaternion[2] = s * 0.5f;
		quaternion[3] = (m01 - m10) * r;
	}
	const SlSimdMath::SlVector4& origin = m_pRacer->GetPhysicsBody()->m_shapeTransform.row[3];
	float position[3];
	position[0] = origin.X();
	position[1] = origin.Y();
	position[2] = origin.Z();
	packet.WriteBytes(reinterpret_cast<const unsigned char*>(&time), 4);
	packet.WriteBytes(reinterpret_cast<const unsigned char*>(position), 0xC);
	packet.WriteBytes(reinterpret_cast<const unsigned char*>(quaternion), 0x10);
}
