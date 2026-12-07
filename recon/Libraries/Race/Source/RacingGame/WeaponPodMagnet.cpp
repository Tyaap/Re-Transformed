#include "Libraries/Race/Source/ServiceFactory.h"
#include "Libraries/Race/Source/RacingGame/CollisionTypes.h"
#include "Libraries/Race/Source/Inventory.h"
#include "Libraries/WeaponPodManager/Common/Source/PickupBehaviour.h"

#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/ServiceList.h"
#include "SlPhysics/Common/SlXML.h"
#include "Libraries/WeaponPodManager/Common/Source/WeaponPodNode.h"
#include "WeaponPodMagnet.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionObjectClasses.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

#include "WeaponPodMagnetSetup.h"
#include <math.h>
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SlPhysics/Common/Shared/SlCollisionWorldClasses.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "WeaponHelpers.h"

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "SlMemory/Common/SlMemory.h"
#include <new>
#include "SePhysics/Common/SePhysicsManager.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
#include "SlPhysics/Common/Shared/SlPhysicsArray.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlColourStatic.h"
#include "Libraries/Race/Source/ServiceHash.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomNode.h"
#include <float.h>
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class SlXMLAttribute;

namespace
{
	const float kAttractSlowSpeed = 26.824545f;        // 60 mph in m/s

	const float kLineLength = 1000.0f;
	const float kDriftFireBlend = 0.7f;
}

// The weapon pods' magnet setup (PickupMagnet::SerialiseSetup saves it as "WeaponPods").
WeaponPodMagnetSetup g_WeaponPodMagnetSetup_WeaponPods =
{
	{ { 0, 45.0f, 20.0f, -3.0f },{ 0, 45.0f, 20.0f, -3.0f },{ 0, 45.0f, 20.0f, -3.0f } },
	0, 0,
	3.0f, 2.0f, 2.0f, 0.0f, 0.3f, 0.1f, 0.5f,
	{ 0.0f, 0.4f, 0.5f },
	0.5f
};    // 0x00B6A118

// The All-Star coins' magnet setup ("AllStarCoins").
WeaponPodMagnetSetup g_WeaponPodMagnetSetup_AllStarCoins =
{
	{ { 0, 45.0f, 20.0f, -3.0f },{ 0, 45.0f, 20.0f, -3.0f },{ 0, 45.0f, 20.0f, -3.0f } },
	0, 0,
	3.0f, 2.0f, 2.0f, 0.0f, 0.3f, 0.1f, 0.5f,
	{ 0.0f, 0.4f, 0.5f },
	0.5f
};    // 0x00B6A180

void PickupMagnet::SetServiceObject(void* racer)
{
	m_pRacer = static_cast<Racer*>(racer);
}

void PickupMagnet::SetDone()
{
	m_state = kState_Done;
}

int PickupMagnet::IsEnabled(Racer* racer)
{
	const Racer* const own = m_pRacer;
	if (own == 0)
	{
		return 0;
	}
	const int drive = own->m_driveMode;
	if (drive >= 3)
	{
		return 0;
	}
	const WeaponPodMagnetSetup::VehicleParams* const block = &m_pSetup->m_vehicles[drive];
	if (block == 0 || block->m_enabled == 0 || (racer->m_statusController.m_activeStatusMask & 0x40) != 0)
	{
		return 0;
	}
	return 1;
}

int PickupMagnet::IsPodAttractable(const WeaponPodInstanceNode& pod, const Racer&)
{
	return pod.m_state == WeaponPodState_Waiting && pod.IsAttractable() != 0;
}

void PickupMagnet::Reset()
{
	m_contactPosition = g_SlVector4_Zero;
	m_podMatrix = g_SlMatrix4_Identity;
	m_offset = g_SlVector4_Zero;
	m_lateral = 0.0f;
	m_longitudinal = 0.0f;
	m_podPosition = g_SlVector4_Zero;
	m_frame = g_SlMatrix4_Identity;
	m_contactTimer = 0.0f;
	m_attractTime = 0.0f;
	m_doneTime = 0.0f;
	m_state = kState_Search;
	m_halfWidth = 0.0f;
	m_numCandidates = 0;
	m_pPod = 0;
	for (unsigned int i = 0; i < 8; ++i)
	{
		m_candidates[i] = 0;
	}
}

void WeaponPodMagnetSetup::VehicleParams::Serialise(SlXMLAttribute* attribute, unsigned int mode, const char* name)
{
	SlXMLAttribute* const section = SlXML::AccessAttribute(attribute, name, mode, 0);
	if (section != 0)
	{
		SlXML::AccessGap(section, "DetectionCone", mode);
		SlXML::AccessF32(section, "ConeAngle", &m_coneAngle, mode, 0.0f, 180.0f, 1.0f);
		SlXML::AccessF32(section, "ConeHeight", &m_coneHeight, mode, 0.0f, 50.0f, 0.1f);
		SlXML::AccessF32(section, "ConeOffset", &m_coneOffset, mode, -50.0f, 50.0f, 0.1f);
	}
}

PickupMagnet::~PickupMagnet()
{
	SlCollisionWorld* const world = m_phantom.m_pWorld;
	if (world != 0)
	{
		world->Remove(&m_phantom);
	}
}

void PickupMagnet::UpdateLateralAttraction(float)
{
	const WeaponPodMagnetSetup* const setup = m_pSetup;
	if (!(m_attractTime > setup->m_attractTimeLat0))
	{
		m_lateral = 0.0f;
		m_podPosition = m_podMatrix.row[3];
		return;
	}
	Racer* const racer = m_pRacer;
	const float top = static_cast<float>(racer->m_topSpeed * 0.44707575f);
	const float t = SlUnitRatio(racer->GetVehicleSpeedMps(), kAttractSlowSpeed, top);
	const float k = (1.0f - t) + t * (1.0f / setup->m_speedScale);
	const float done = powf(m_attractTime - setup->m_attractTimeLat0 * k, setup->m_accelExpLat);
	const float whole = powf((setup->m_attractTimeLat1 - setup->m_attractTimeLat0) * k, setup->m_accelExpLat);
	const float share = done / whole;
	m_lateral = share >= 0.0f ? (share <= 1.0f ? share : 1.0f) : 0.0f;
	(SlSimdMath::SlVec::Splat(m_lateral) * m_offset + SlSimdMath::SlVec(m_podMatrix.row[3])).Store(m_podPosition);
}

void PickupMagnet::UpdateLongitudinalAttraction(float)
{
	const WeaponPodMagnetSetup* const setup = m_pSetup;
	if (!(m_attractTime > setup->m_attractTimeLong0))
	{
		m_longitudinal = 0.0f;
		return;
	}
	Racer* const racer = m_pRacer;
	const float top = static_cast<float>(racer->m_topSpeed * 0.44707575f);
	const float t = SlUnitRatio(racer->GetVehicleSpeedMps(), kAttractSlowSpeed, top);
	const float k = (1.0f - t) + t * (1.0f / setup->m_speedScale);
	const float done = powf(m_attractTime - setup->m_attractTimeLong0 * k, setup->m_accelExpLong);
	const float whole = powf((setup->m_attractTimeLong1 - setup->m_attractTimeLong0) * k, setup->m_accelExpLong);
	float share = done / whole;
	if (share < 0.0f)
	{
		share = 0.0f;
	}
	else if (share > 1.0f)
	{
		share = 1.0f;
	}
	m_longitudinal = share;
	const SlSimdMath::SlVector4& position = m_pRacer->GetPhysPosition();
	(SlSimdMath::SlVec::Splat(m_longitudinal) * (SlSimdMath::SlVec(position) - SlSimdMath::SlVec(m_podPosition))
		+ SlSimdMath::SlVec(m_podPosition)).Store(m_podPosition);
}

// The collision listener part. OnAddResult: while the magnet is active (its racer and its phantom) and not yet holding, a touched
// pod (the user data of the result's object that is not the magnet's, flag 0x100 of the object) that can be attracted joins the
// pods (at most 8) unless it is there. OnAddPoint keeps the contact's position (the same way round) and full strength.

void PickupMagnet::OnAddResult(const SlCollisionResultInfo& info)
{
	if (m_pRacer == 0 || m_hasPhantom == 0 || m_state != kState_Search)
	{
		return;
	}
	const SlCollisionObject* object = info.m_pObjectA;
	if ((object->m_pShape->m_collisionType & CollisionTypes_Pickup) == 0)
	{
		object = info.m_pObjectB;
	}
	WeaponPodInstanceNode* const pod = static_cast<WeaponPodInstanceNode*>(object->m_pUserData);
	if (pod == 0 || IsPodAttractable(*pod, *m_pRacer) == 0)
	{
		return;
	}
	const unsigned int count = m_numCandidates;
	if (count >= 8)
	{
		return;
	}
	for (unsigned int i = 0; i < count; ++i)
	{
		if (m_candidates[i] == pod)
		{
			return;
		}
	}
	m_candidates[count] = pod;
	++m_numCandidates;
}

void PickupMagnet::OnAddPoint(SlCollisionPoint* point)
{
	if (m_pRacer == 0 || m_hasPhantom == 0)
	{
		return;
	}
	if ((point->m_pObjectA->m_pShape->m_collisionType & CollisionTypes_Pickup) != 0)
	{
		const __m128 position = SlSimdMath::SlVec(point->m_worldB).m;
		m_contactTimer = 1.0f;
		SlSimdMath::SlVec(position).Store(m_contactPosition);
		return;
	}
	const __m128 position = SlSimdMath::SlVec(point->m_worldA).m;
	m_contactTimer = 1.0f;
	SlSimdMath::SlVec(position).Store(m_contactPosition);
}

int WeaponPodMagnet::IsPodAttractable(const WeaponPodInstanceNode& pod, const Racer& racer)
{
	// weapon pods only, not during an All-Star move, and only when the racer has room for the
	// weapon (or holds one a super pick-up may replace)
	int attractable = 0;
	if (pod.m_state == WeaponPodState_Waiting && pod.IsAttractable() != 0 && pod.IsAllStarCoin() == 0 && (racer.m_statusController.m_activeStatusMask & 0x40) == 0)
	{
		if (racer.IsArmed() == 0)
		{
			attractable = 1;
		}
		else if (pod.IsSuperWeaponPod() != 0)
		{
			const Inventory* const inventory =
				static_cast<const Inventory*>(const_cast<ServiceList&>(racer.m_services).GetService(ServiceHash_INVENTORY));
			if (inventory != 0 && inventory->IsWeaponReplaceableBySuperPickup() != 0)
			{
				attractable = 1;
			}
		}
	}
	return attractable;
}

int AllStarCoinMagnet::IsPodAttractable(const WeaponPodInstanceNode& pod, const Racer& racer)
{
	int attractable = 0;
	if (pod.m_state == WeaponPodState_Waiting && pod.IsAttractable() != 0 && pod.IsAllStarCoin() != 0)
	{
		// the coin may have a filter of its own
		const WeaponPodInstanceNode::PickupCallback filter = pod.m_pPickupCallback;
		if (filter != 0)
		{
			return filter(const_cast<WeaponPodInstanceNode*>(&pod), const_cast<Racer*>(&racer));
		}
		attractable = 1;
	}
	return attractable;
}

void WeaponPodMagnetSetup::Serialise(SlXMLAttribute* parent, unsigned int mode, const char* name)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, name, mode, 0);
	SlXML::AccessGap(group, "Debug", mode);
	SlXML::AccessBool(group, "RenderDebug", &m_renderDebug, mode);
	SlXML::AccessBool(group, "RenderDebugCone", &m_renderDebugCone, mode);
	SlXML::AccessGap(group, "VechicleTypes", mode);
	SlXML::AccessBool(group, "Enabled_Car", &m_vehicles[0].m_enabled, mode);
	SlXML::AccessBool(group, "Enabled_Boat", &m_vehicles[2].m_enabled, mode);
	SlXML::AccessBool(group, "Enabled_Plane", &m_vehicles[1].m_enabled, mode);
	SlXML::AccessGap(group, "AttractionBehaviour", mode);
	SlXML::AccessF32(group, "SpeedScale", &m_speedScale, mode, 0.0f, 20.0f, 0.01f);
	SlXML::AccessF32(group, "AccelExpLat", &m_accelExpLat, mode, 0.0f, 10.0f, 0.1f);
	SlXML::AccessF32(group, "AccelExpLong", &m_accelExpLong, mode, 0.0f, 10.0f, 0.1f);
	SlXML::AccessF32(group, "AttractTimeLat0", &m_attractTimeLat0, mode, 0.0f, 10.0f, 0.01f);
	SlXML::AccessF32(group, "AttractTimeLat1", &m_attractTimeLat1, mode, 0.0f, 10.0f, 0.01f);
	SlXML::AccessF32(group, "AttractTimeLong0", &m_attractTimeLong0, mode, 0.0f, 10.0f, 0.01f);
	SlXML::AccessF32(group, "AttractTimeLong1", &m_attractTimeLong1, mode, 0.0f, 10.0f, 0.01f);
	SlXML::AccessGap(group, "ResetTime", mode);
	SlXML::AccessF32(group, "ResetTime", &m_resetTime, mode, 0.0f, 10.0f, 0.01f);
	m_vehicles[1].Serialise(group, mode, "Plane");
	m_vehicles[2].Serialise(group, mode, "Boat");
	m_vehicles[0].Serialise(group, mode, "Car");
}

PickupMagnet::PickupMagnet(const void* setup)
	: m_pRacer(0), m_hasPhantom(0), m_pSetup(static_cast<const WeaponPodMagnetSetup*>(setup)), m_pShape(0)
{
	Reset();
}

void PickupMagnet::UpdateServicePostIntegrate(float dt)
{
	using namespace SlSimdMath;
	Racer* const racer = m_pRacer;
	if (racer == 0 || m_hasPhantom == 0 || racer->m_driveMode > ::eDriveMode_Boat)
	{
		return;
	}
	const WeaponPodMagnetSetup::VehicleParams* const cone = &m_pSetup->m_vehicles[racer->m_driveMode];
	if (cone == 0 || IsEnabled(racer) == 0)
	{
		return;
	}

	// the detection box along the heading
	const float halfWidth = tanf(cone->m_coneAngle * kDegreesToRadians * 0.5f) * cone->m_coneHeight;
	m_halfWidth = halfWidth;
	const float halfLength = (cone->m_coneOffset + cone->m_coneHeight) * 0.5f;
	SlCollShapeBox* const shape = m_pShape;
	shape->SetHalfExtents(SlSimdMath::SlVector4(SlSimdMath::SlVec(halfWidth, halfWidth, halfLength, 0.0f)));

	if (racer->GetPhysicsBody() != 0)
	{
		// the frame: heading (velocity, or the ideal fire direction in a drift) flattened on the track, side, up
		if (racer->IsDrifting() != 0 && racer->GetDriveMode(1) != ::eDriveMode_Plane)
		{
			m_frame.row[2] = WeaponHelpers::GetIdealFireDirection(*racer->GetPhysicsBody(), kDriftFireBlend);
		}
		else
		{
			m_frame.row[2] = racer->GetPhysicsBody()->m_velocity.m_linear;
		}
		SlVec up;
		if (racer->GetDriveMode(1) != ::eDriveMode_Plane)
		{
			up = SlVec(*racer->GetTrackUp());
			(SlVec(m_frame.row[2]) - Dot3Splat(up, SlVec(m_frame.row[2])) * up).Store(m_frame.row[2]);
		}
		else
		{
			up = SlVec(racer->GetPhysicsBody()->m_shapeTransform.row[1]);
		}
		Normalise3(SlVec(m_frame.row[2])).Store(m_frame.row[2]);
		Cross3(up, SlVec(m_frame.row[2])).Store(m_frame.row[0]);
		Normalise3(SlVec(m_frame.row[0])).Store(m_frame.row[0]);
		Cross3(SlVec(m_frame.row[2]), SlVec(m_frame.row[0])).Store(m_frame.row[1]);
		Normalise3(SlVec(m_frame.row[1])).Store(m_frame.row[1]);
		m_frame.row[3] = racer->GetPhysicsBody()->m_shapeTransform.row[3];
		(SlVec(m_frame.row[3]) + SlVec::Splat(1.0f) * SlVec(m_frame.row[1])).Store(m_frame.row[3]);
	}
	// the box sits half its length ahead
	SlMatrix4 placement;
	placement.row[0] = m_frame.row[0];
	placement.row[1] = m_frame.row[1];
	placement.row[2] = m_frame.row[2];
	placement.row[3] = m_frame.row[3];
	(SlVec(placement.row[3]) + SlVec(placement.row[2]) * SlVec::Splat(halfLength)).Store(placement.row[3]);
	(&m_phantom)->SetWorldTransform(placement);

	switch (m_state)
	{
	case kState_Search:
	{
		if (Racer_IsRemoteRacer(racer) != 0)
		{
			break;
		}
		m_numCandidates = 0;
		for (unsigned int i = 0; i < 8; ++i)
		{
			m_candidates[i] = 0;
		}
		if (m_phantom.m_pWorld != 0)
		{
			m_phantom.InternalCheckPairs(1);
		}
		if (m_numCandidates == 0)
		{
			break;
		}
		float nearest = FLT_MAX;
		m_pPod = 0;
		const SlVector4& position = racer->GetPhysPosition();
		for (unsigned int i = 0; i < m_numCandidates; ++i)
		{
			WeaponPodInstanceNode* const pod = m_candidates[i];
			if (pod == 0)
			{
				continue;
			}
			const SlVec toPod = SlVec(pod->m_world.row[3]) - SlVec(position);
			const SlVector4 lineEnd = SlVec(position) + SlVec::Splat(kLineLength) * SlVec(m_frame.row[2]);
			SlVector4 onLine;
			WeaponHelpers::NearestPointToLine(pod->m_world.row[3], position, lineEnd, onLine);
			const SlVec away = SlVec(SlVec(onLine)) - SlVec(position);
			const float distance = Sqrt(Dot3(away, away)).X();
			if (!(distance < nearest))
			{
				continue;
			}
			const SlVec forward(SlVector4(m_frame.row[2]));
			if (!(0.0f < Dot3(forward, toPod).X()))
			{
				continue;
			}
			const SlVec base = SlVec(position) + forward * cone->m_coneOffset;
			const SlVec toPodFromBase = Normalise3(SlVec(pod->m_world.row[3]) - base);
			float cosine = Dot3(forward, toPodFromBase).X();
			if (cosine < -1.0f)
			{
				cosine = -1.0f;
			}
			else if (cosine > 1.0f)
			{
				cosine = 1.0f;
			}
			if (acosf(cosine) < cone->m_coneAngle * kDegreesToRadians * 0.5f)
			{
				m_pPod = pod;
				nearest = distance;
				m_podMatrix.row[0] = pod->m_world.row[0];
				m_podMatrix.row[1] = pod->m_world.row[1];
				m_podMatrix.row[2] = pod->m_world.row[2];
				m_podMatrix.row[3] = pod->m_world.row[3];
			}
		}
		WeaponPodInstanceNode* const chosen = m_pPod;
		if (chosen == 0 || chosen->CanRacerPickMeUp(racer) == 0)
		{
			break;
		}
		const SlVector4 lineEnd = SlVec(m_frame.row[2]) * kLineLength + SlVec(position);
		WeaponHelpers::NearestPointToLine(m_podMatrix.row[3], position, lineEnd, m_target);
		const SlCollShapeBox* const mesh = chosen->m_pBox;
		if (mesh != 0)
		{
			const float height = mesh->m_halfExtents.Y();
			const int mode = racer->GetDriveMode(1);
			switch (mode)
			{
			case ::eDriveMode_Car:
			{
				const SlVector4 down = SlVec(*racer->GetTrackUp()) * -height;
				if (racer->m_collisionRay.RayCast(m_target, down, CollisionTypes_World, 0, 1, 0.0f, 1) != 0)
				{
					const SlCollisionRayCastResult* const hit = racer->m_collisionRay.m_pResults;
					m_target = SlVec(hit->m_normal) * height + SlVec(hit->m_point);
				}
				break;
			}
			case ::eDriveMode_Boat:
				WaterSurfaceProperties water(1);
				SlVector4 depth(SlVec(height, 0.0f, 0.0f, 0.0f));
				if (Racer::GetWaterProperties(m_target, *reinterpret_cast<const SlSimdFloat*>(&depth), water) != 0)
				{
					m_target = SlVec(water.m_surface) + SlVec(water.m_normal) * height;
				}
				break;
			}
		}
		m_offset = SlVec(SlVector4(m_target)) - SlVec(SlVector4(m_podMatrix.row[3]));
		chosen->BeginAttract(racer);
		m_attractTime = 0.0f;
		m_state = kState_Attract;
		chosen->UpdateAttract(m_podMatrix);
		break;
	}
	case kState_Attract:
	{
		WeaponPodInstanceNode* const pod = m_pPod;
		bool behind = true;
		if (pod != 0)
		{
			m_attractTime += dt;
			UpdateLateralAttraction(dt);
			UpdateLongitudinalAttraction(dt);
			const float progress = m_lateral < m_longitudinal ? m_lateral : m_longitudinal;
			float scale = 1.0f - progress;
			if (scale < 0.1f)
			{
				scale = 0.1f;
			}
			SlMatrix4R matrix(SlMatrix4R::At(&m_podMatrix));
			(SlVec::Splat(scale) * SlVec(matrix.row[0])).Store(matrix.row[0]);
			(SlVec::Splat(scale) * SlVec(matrix.row[1])).Store(matrix.row[1]);
			(SlVec::Splat(scale) * SlVec(matrix.row[2])).Store(matrix.row[2]);
			SlVec(m_podPosition).Store(matrix.row[3]);
			pod->UpdateAttract(matrix.AsMatrix4());
			const SlVector4& position = racer->GetPhysPosition();
			const float ahead = Dot3(SlVec(m_podPosition) - SlVec(position), SlVec(m_frame.row[2])).X();
			behind = !(ahead > 0.0f);
		}
		if (behind && racer->IsLocallyControlled() != 0)
		{
			pod->EndAttract();
		}
		const int podState = m_pPod->m_state;
		if (podState == WeaponPodState_Off || podState == WeaponPodState_Collected)
		{
			m_state = kState_Done;
		}
		break;
	}
	case kState_Done:
		m_doneTime = dt + m_doneTime;
		if (m_doneTime >= m_pSetup->m_resetTime)
		{
			Reset();
		}
		break;
	}
	m_contactTimer -= dt;
}

void PickupMagnet::SerialiseSetup(SlXMLAttribute* parent, unsigned int mode)
{
	g_WeaponPodMagnetSetup_WeaponPods.Serialise(parent, mode, "WeaponPods");
	g_WeaponPodMagnetSetup_AllStarCoins.Serialise(parent, mode, "AllStarCoins");
}

void PickupMagnet::InitialiseService()
{
	if (m_hasPhantom == 0)
	{
		void* const memory = SlPhysicsAllocator::ms_pAllocateFunc(0x100, 0x10);
		SlCollShapeBox* const shape = new (memory) SlCollShapeBox();
		m_pShape = shape;
		if (shape != 0)
		{
			shape->m_collisionType = CollisionTypes_Magnet;
			m_pShape->m_collisionFlags = CollisionTypes_Pickup;
			SlCollisionPhantom* const phantom = &m_phantom;
			phantom->m_debugColour = SlColourStatic<SlColourRGBA>::MAGENTA.m_packed;
			phantom->SetName("WeaponPodMagnetPhantom");
			phantom->SetShape(m_pShape);
			phantom->SetCollisionListener(this);
			phantom->SetCollisionType(CollisionTypes_Magnet);
			phantom->SetCollisionFlags(CollisionTypes_Pickup);
			if (m_pRacer != 0)
			{
				const SePtr<SeInstanceNode > shadow = m_pRacer->GetNode();
				phantom->SetWorldTransform(static_cast<SeInstanceTransformNode*>(shadow.Get())->m_world);
			}
			SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world.Add(phantom);
			m_hasPhantom = 1;
		}
	}
	Reset();
}
