#include "NetworkMethodLinearLeastSquares.h"
#include "Libraries/Race/Source/RacerCompressedPosition.h"
#include "VecLinearLeastSquares.h"
#include "Libraries/Race/Source/NetCompressedVector.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/RacerNetworkService.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Libraries/SumoNet/SumoNet/NetInPacket.h"
#include "Libraries/SumoNet/SumoNet/NetMatchPeer.h"
#include "Libraries/SumoNet/SumoNet/NetOutPacket.h"
#include "NetPacketObject.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlQuaternion.h"
#include <new>
#include <math.h>
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/RaceNetworkManager.h"
#include "Libraries/Race/Source/NetVecCompress.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/RacingGame/NetworkMethodLinear.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// The packet: the compressed position, the compressed velocity (-2000..2000 in 16 bits), the body's whole
// matrix (0x40 bytes, applied straight to the body when the packet is for a replay) and the orientation
// compressed into 29 bits, from the quaternion. Sending extrapolates both fits to two seconds after the
// service's clock; receiving adds the samples at that time (less the peer's latency) and refits. Init
// clears the time, resets the method and the compressed values.

namespace
{
	const unsigned int kLeadMilliseconds = 2000;
}

void NetworkMethodLinearLeastSquares::Init()
{
	m_time = 0.0f;
	ResetMethod();
	m_packedOrientation = 0;
	m_position.Initialise();
	m_velocity.Initialise();
}

// The least squares network method keeps two fits and a compressed position
//; its packet carries that position and 0x24E more bytes.

void NetworkMethodLinearLeastSquares::ResetMethod()
{
	m_positionFit.Reset();
	m_velocityFit.Reset();
}

int NetworkMethodLinearLeastSquares::GetPacketDataSize()
{
	return m_position.GetPacketSize() + 0x24E;
}

int NetworkMethodLinearLeastSquares::IsValidData()
{
	return m_velocityFit.IsValid() && m_positionFit.IsValid();
}

void NetworkMethodLinearLeastSquares::ExtrapolateAndCompress()
{
	RacerNetworkService* const service = m_pService;
	if (service == 0)
	{
		return;
	}
	const unsigned int ahead = service->GetUIntTime() + kLeadMilliseconds;
	const SlSimdMath::SlVector4 time = SlSimdMath::SlVec::Splat(static_cast<float>(ahead) / 1000.0f);
	m_position.SetVector(m_positionFit.Get(time));
	m_velocity.SetVector(m_velocityFit.Get(time));
	NetQuaternionCompress(kOrientationBits, SlSimdMath::SlQuaternion::At(m_orientation), m_packedOrientation);
}

void NetworkMethodLinearLeastSquares::DecompressAndInterpolate(SumoNet::NetMatchPeer* peer)
{
	if (m_pService == 0)
	{
		return;
	}
	int latency = 0;
	if (peer != 0)
	{
		latency = peer->GetLatency();
	}
	const unsigned int when = m_pService->GetUIntTime() + (kLeadMilliseconds - latency);
	const SlSimdMath::SlVector4 time = SlSimdMath::SlVec::Splat(static_cast<float>(when) / 1000.0f);
	const SlSimdMath::SlVector4 position = m_position.GetVector();
	const SlSimdMath::SlVector4 velocity = m_velocity.GetVector();
	NetQuaternionDecompress(kOrientationBits, m_packedOrientation, SlSimdMath::SlQuaternion::At(m_orientation));
	m_positionFit.Add(time, position);
	m_velocityFit.Add(time, velocity);
	m_positionFit.FindBestFit();
	m_velocityFit.FindBestFit();
}

NetworkMethodLinearLeastSquares::NetworkMethodLinearLeastSquares(Racer* racer, RacerNetworkService* service) : NetworkMethodBase(racer, service), m_time(0.0f), m_position(0),
m_velocity(-2000.0f, 2000.0f, 0x10)
{
}

// the destructor: the compressed velocity and position members go, then the base
NetworkMethodLinearLeastSquares::~NetworkMethodLinearLeastSquares()
{
}

void NetworkMethodLinearLeastSquares::UpdateLocal(float)
{
	RacerNetworkService* const service = m_pService;
	if (RaceNetworkManager::ms_pSE_RTTI_SINGLETON == 0 || service == 0)
	{
		return;
	}
	const SlSimdMath::SlVector4 time = SlSimdMath::SlVec::Splat(service->GetFloatTime());
	const SlSimdMath::SlVector4& position = m_pRacer->GetPhysicsBody()->m_shapeTransform.row[3];
	const SlSimdMath::SlVector4& velocity = m_pRacer->GetPhysicsBody()->m_velocity.m_linear;
	m_positionFit.Add(time, position);
	m_velocityFit.Add(time, velocity);
	m_positionFit.FindBestFit();
	m_velocityFit.FindBestFit();
	{
		// the shape's orientation as a quaternion (x, y, z, w)
		const SlSimdMath::SlMatrix4& matrix = m_pRacer->GetPhysicsBody()->m_shapeTransform;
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
		SlSimdMath::SlVec(x, y, z, w).Store(m_orientation);
	}
}

// UpdateRemote (with a network manager and valid fits): over the time since the last update the
// remote car is steered towards the fit: a fresh fit through the body's position now, where its
// velocity takes it, the fits' last sample and that sample stepped back along the fitted
// velocity gives the position to reach; within 6 m the body takes the velocity that gets it
// there, further away it is put there. Its orientation turns a tenth of the way (slerp) towards
// the received quaternion, its position kept.
void NetworkMethodLinearLeastSquares::UpdateRemote(float)
{
	using namespace SlSimdMath;
	RacerNetworkService* const service = m_pService;
	if (RaceNetworkManager::ms_pSE_RTTI_SINGLETON == 0 || service == 0)
	{
		return;
	}
	const float now = service->GetFloatTime();
	if (IsValidData())
	{
		const SlVector4 lastTime = SlVec::Splat(m_time);
		const float elapsed = now - m_time;
		if (elapsed > 0.0f)
		{
			const SlVector4 step = SlVec::Splat(elapsed);
			const SlVector4& position = m_pRacer->GetPhysicsBody()->m_shapeTransform.row[3];
			const SlVector4 predicted = SlVec(m_pRacer->GetPhysicsBody()->m_velocity.m_linear) * SlVec(step) + position;
			const SlVector4 nowTime = SlVec(step) + lastTime;
			SlVector4 tailTime;
			SlVector4 tailVelocity;
			SlVector4 tailPosition;
			m_velocityFit.GetTail(tailTime, tailVelocity);
			m_positionFit.GetTail(tailTime, tailPosition);
			const SlVector4 backTime = SlVec(tailTime) - step;
			const SlVector4 backPosition = SlVec(tailPosition) - SlVec(tailVelocity) * step;
			VecLinearLeastSquares fit;
			fit.Add(lastTime, position);
			fit.Add(nowTime, predicted);
			fit.Add(backTime, backPosition);
			fit.Add(tailTime, tailPosition);
			fit.FindBestFit();
			const SlVector4 target = fit.Get(nowTime);
			const SlVec change = SlVec(target) - position;
			if (Sqrt(LengthSq3(change)).X() > 6.0f)
			{
				SlMatrix4R moved = SlMatrix4R::At(&m_pRacer->GetPhysicsBody()->m_worldTransform);
				SlSimdMath::SlVec(target).Store(moved.row[3]);
				m_pRacer->GetPhysicsBody()->SetWorldTransform(moved.AsMatrix4());
			}
			else
			{
				const SlVector4 velocity = change / step;
				m_pRacer->GetPhysicsBody()->SetLinearVelocity(velocity);
			}

			// a tenth of the way to the received orientation
			// the shape's orientation as a quaternion (x, y, z, w)
			const SlSimdMath::SlMatrix4& matrix = m_pRacer->GetPhysicsBody()->m_shapeTransform;
			const float shape0[3] = { matrix.row[0].X(), matrix.row[0].Y(), matrix.row[0].Z() };
			const float shape1[3] = { matrix.row[1].X(), matrix.row[1].Y(), matrix.row[1].Z() };
			const float shape2[3] = { matrix.row[2].X(), matrix.row[2].Y(), matrix.row[2].Z() };
			float x, y, z, w;
			const float trace = shape1[1] + shape0[0] + shape2[2];
			if (trace > 0.0f)
			{
				const float root = sqrtf(trace + 1.0f);
				const float k = 0.5f / root;
				x = k * (shape1[2] - shape2[1]);
				y = (shape2[0] - shape0[2]) * k;
				z = (shape0[1] - shape1[0]) * k;
				w = root * 0.5f;
			}
			else if (shape0[0] > shape1[1] && shape0[0] > shape2[2])
			{
				const float root = sqrtf(((shape0[0] + 1.0f) - shape1[1]) - shape2[2]);
				const float k = 0.5f / root;
				x = root * 0.5f;
				y = k * (shape1[0] + shape0[1]);
				z = (shape0[2] + shape2[0]) * k;
				w = (shape1[2] - shape2[1]) * k;
			}
			else if (shape1[1] > shape2[2])
			{
				const float root = sqrtf(((shape1[1] + 1.0f) - shape0[0]) - shape2[2]);
				const float k = 0.5f / root;
				x = k * (shape1[0] + shape0[1]);
				y = root * 0.5f;
				z = (shape2[1] + shape1[2]) * k;
				w = (shape2[0] - shape0[2]) * k;
			}
			else
			{
				const float root = sqrtf(((shape2[2] + 1.0f) - shape0[0]) - shape1[1]);
				const float k = 0.5f / root;
				x = k * (shape0[2] + shape2[0]);
				y = (shape2[1] + shape1[2]) * k;
				z = root * 0.5f;
				w = (shape0[1] - shape1[0]) * k;
			}
			const SlVec to(m_orientation);
			SlVec from(x, y, z, w);
			float cosine = Dot4(to, from).X();
			if (cosine < 0.0f)
			{
				cosine = -cosine;
				from = SlVec::Zero() - from;
			}
			const double kTurnShare = 0.1f;
			float fromWeight;
			float toWeight;
			if (!(kSlerpLimit > cosine))
			{
				fromWeight = static_cast<float>(1.0f - kTurnShare);
				toWeight = static_cast<float>(kTurnShare);
			}
			else
			{
				const float angle = acosf(cosine);
				const float inverse = 1.0f / sinf(angle);
				fromWeight = sinf(static_cast<float>(angle * (1.0f - kTurnShare))) * inverse;
				toWeight = sinf(static_cast<float>(angle * kTurnShare)) * inverse;
			}
			const SlVector4 r = SlVec::Splat(toWeight) * to + SlVec::Splat(fromWeight) * from;
			SlVector4 row0;
			SlVector4 row1;
			SlVector4 row2;
			QuaternionToRows(&r.X(), row0, row1, row2);
			SlMatrix4A m;
			CopyMatrix(m, m_pRacer->GetPhysicsBody()->m_worldTransform);
			SlSimdMath::SlVec(row0).Store(&m.r0.X());
			SlSimdMath::SlVec(row1).Store(&m.r1.X());
			SlSimdMath::SlVec(row2).Store(&m.r2.X());
			m_pRacer->GetPhysicsBody()->SetWorldTransform(m.AsMatrix4());
		}
	}
	m_time = now;
}

void NetworkMethodLinearLeastSquares::WritePacket(SumoNet::NetOutPacket& packet)
{
	ExtrapolateAndCompress();
	m_position.Write(packet);
	m_velocity.Write(packet);
	SlSimdMath::SlMatrix4 matrix;
	SlSimdMath::SlMat(m_pRacer->GetPhysicsBody()->m_worldTransform).Store(matrix);
	NetWriteObject(packet, matrix);
	packet.Write(static_cast<unsigned int>(m_packedOrientation), kOrientationBits);
}

void NetworkMethodLinearLeastSquares::ReadPacket(SumoNet::NetInPacket& packet, SumoNet::NetMatchPeer* peer, bool replay)
{
	m_position.Read(packet);
	m_velocity.Read(packet);
	SlSimdMath::SlMatrix4 matrix;
	NetReadObject(packet, matrix);
	m_packedOrientation = packet.Read(kOrientationBits);
	DecompressAndInterpolate(peer);
	if (replay)
	{
		m_time = m_pService->GetFloatTime();
		m_pRacer->GetPhysicsBody()->SetWorldTransform(matrix);
	}
}
