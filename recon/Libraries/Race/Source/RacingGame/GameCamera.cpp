#include "CameraBase.inl"
#include "SeRender/Common/SeWindow.h"
#include "SeCore/Common/SeTickRate.h"
#include "Libraries/Race/Source/RacingGame/CollisionMaterial.h"
#include "Libraries/Race/Source/RacingGame/CollisionTypes.h"
#include "SlPhysics/Common/Shared/SlBoatPhysics.h"
#include "CameraApprovalViewerSubject.h"
#include "SlPhysics/Common/Shared/CarPhysics.h"
#include "CustomCamera.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "FreeCamera.h"
#include "GameCamera.h"
#include "GameCameraChase.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "Libraries/Race/Source/OrbitalCamera.h"
#include "PursuitEndCamera.h"
#include "RaceHandler.h"
#include "Race_GameTypeBase.h"
#include "Libraries/Race/Source/Racer.h"
#include "ReplayCamera.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "Libraries/Race/Source/ServiceList.h"
#include "SlPhysics/Common/Shared/SlAeroplane.h"
#include "SlPhysics/Common/Camera/SlCameraAeroplaneSubject.h"
#include "SlPhysics/Common/Camera/SlCameraBase.h"
#include "SlPhysics/Common/Camera/SlCameraBoatSubject.h"
#include "SlPhysics/Common/Camera/SlCameraCarSubject.h"
#include "SlPhysics/Common/Camera/SlCameraChase.h"
#include "SlPhysics/Common/Shared/SlCameraComponentCollisionInstance.h"
#include "Libraries/Race/Source/StateBase.h"
#include "TrackPreviewCamera.h"
#include "TrackSideCamera.h"
#include "VersusCamera.h"
#include "RacerMarkerService.h"
#include "SeSceneGraph/Common/SeSceneGraphCache.h"
#include "SlPhysics/Common/SlCollShapeClasses.h"
#include "SlPhysics/Common/SlCollisionObjectClasses.h"
#include "SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SlPhysics/Common/Shared/SlPhysicsArray.h"
#include "SlPhysics/Common/SlPhysicsManagerClass.h"
#include "SlMaths/Common/SlQuaternionSimd.h"
#include "SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/GenHashTable_GameHashes.h"
#include "RacerCollisionListener.h"
#include "Libraries/Race/Source/SuMTRand.h"
#include "SlMaths/Common/SlVector4.h"
#include "SeRender/Common/SeCamera.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeCore/Common/SeNodeBase.h"
#include "Libraries/Race/Source/GenHashTable_ServiceHashes.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <math.h>

extern const float g_GameCamera_SettleMin = 9e+09f;  // 0x00A1C508
extern const float g_GameCamera_SettleMax = 9.000001e+09f;  // 0x00A1C50C

// four frames to settle, the current camera resets, no blend, and its subject resets
// (both with 0); the racer's markers stop smoothing.
void GameCamera::Reset()
{
	m_settleCamera = kCamera_TrackSide;
	m_pCameras[m_type]->m_subjectChanged = 1;
	m_blendTime = 0.0f;
	m_settleDirX = 0.0f;
	m_settleDirZ = 0.0f;
	SlCameraSubject* const subject = m_pCameras[m_type]->m_pSubject;
	if (subject != 0)
	{
		subject->Reset();
		subject->Update(0.0f);
	}
	RacerMarkers::RacerMarkerService* const markers =
		static_cast<RacerMarkers::RacerMarkerService*>(m_pRacer->m_services.GetService(ServiceHash_RACERMARKERSERVICE));
	if (markers != 0)
	{
		markers->ResetSmoothMarkers();
	}
}

// The current camera moves, but for a third of a second only a share of its move is kept: its eye slides
// into its new place.
void GameCamera::HandleRespotFreeze(float dt)
{
	using namespace SlSimdMath;
	SlCameraBase* const camera = m_pCameras[m_type];
	const SlVec before(camera->m_info.m_position);
	camera->Update(dt);
	// (seconds, and the share as a rate a second: the original counted 20 updates and kept the share at each)
	const float kBlendTime = 20.0f / 60.0f;
	float share = 1.0f - m_delay / kBlendTime;
	m_delay = m_delay + dt;
	if (share < 0.0f)
	{
		share = 0.0f;
	}
	else if (share > 1.0f)
	{
		share = 1.0f;
	}
	share = SeTickRate::FractionOfShare(share, dt);
	(SlVec::Splat(share) * (SlVec(camera->m_info.m_position) - before) + before).Store(camera->m_info.m_position);
}

// Part of the way from one view to another; "smooth" eases the part in and out along a half cosine. The alignment
// padding stays as it was.
void SlCameraInfo::Blend(const SlCameraInfo& to, float t, SlCameraInfo& out, int smooth) const
{
	using namespace SlSimdMath;
	if (smooth != 0)
	{
		const float phase = static_cast<float>(t * static_cast<double>(kPi));
		const float wave = cosf(phase);
		t = 1.0f - (wave + 1.0f) * 0.5f;
	}
	const float rest = 1.0f - t;
	const SlVec amount = SlVec::Splat(t);
	(amount * (SlVec(to.m_position) - m_position) + m_position).Store(out.m_position);
	((SlVec(to.m_lookAt) - m_lookAt) * amount + m_lookAt).Store(out.m_lookAt);
	((SlVec(to.m_up) - m_up) * amount + m_up).Store(out.m_up);
	out.m_fov = to.m_fov * t + rest * m_fov;
	out.m_nearClip = to.m_nearClip * t + m_nearClip * rest;
	out.m_farClip = rest * m_farClip + to.m_farClip * t;
}

// The cameras go, then the four subjects (made in the physics allocator's memory); the collision instance and the
// base's camera node follow as members and base.
GameCamera::~GameCamera()
{
	for (int i = 0; i < 13; ++i)
	{
		if (m_pCameras[i] != 0)
		{
			delete m_pCameras[i];
			m_pCameras[i] = 0;
		}
	}
	SlPhysicsAllocator::Destruct(m_pSubjectCar);
	SlPhysicsAllocator::Destruct(m_pSubjectAir);
	SlPhysicsAllocator::Destruct(m_pSubjectBoat);
	SlPhysicsAllocator::Destruct(m_pSubjectPreview);
}

// The camera's collision probe joins the physics world.
void GameCamera::AddToWorld()
{
	m_collision.AddCollisionToWorld(SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager, 1,
		CollisionTypes_World | CollisionTypes_Unknown4 | CollisionTypes_Unknown200,
		CollisionTypes_World | CollisionTypes_Unknown4 | CollisionTypes_Racer | CollisionTypes_Boat | CollisionTypes_Plane | CollisionTypes_Unknown200, 0x400);
}

void GameCamera::OnAddPoint(SlCollisionPoint* point)
{
	unsigned int material = point->m_material[0];
	const unsigned int interested = RacerCollisionListener::GetVehicleInterestedCollisionMaterials(m_pRacer);
	material = RacerCollisionListener::RemoveIgnoredFlags(material);
	if ((interested & ~CollisionMaterial_PassThrough & material) == 0)
	{
		point->m_impulseScale[0] = 0.0f;
		point->m_impulseScale[1] = 0.0f;
		point->m_impulseScale[2] = 0.0f;
		point->m_impulseScale[3] = 0.0f;
	}
}

bool GameCamera::OnRayHit(const SlCollisionRayCastResult& result)
{
	int ignored = 0;
	const unsigned int material = result.m_material[0];
	const unsigned int interested = RacerCollisionListener::GetVehicleInterestedCollisionMaterials(m_pRacer) & ~CollisionMaterial_PassThrough;
	if ((interested & RacerCollisionListener::RemoveIgnoredFlags(material)) == 0)
	{
		ignored = 1;
	}
	return ignored == 0;
}

void GameCamera::OnCustomCollision(SlCameraInfo* info, SlCameraComponentCollisionInstance* collision)
{
	const float radius = m_collision.m_pSphere->m_radius;
	const SlSimdMath::SlVector4& up = m_pCameras[m_type]->m_pSubject->m_up;
	SlSimdMath::SlVector4 probe;
	(SlSimdMath::SlVec(info->m_position) - SlSimdMath::SlVec(up) * radius).Store(probe);
	WaterSurfaceProperties water(1);
	if (Racer::GetWaterProperties3(probe, water) != 0)
	{
		SlSimdMath::SlVector4 offset;
		(SlSimdMath::SlVec(water.m_surface) - SlSimdMath::SlVec(probe)).Store(offset);
		collision->UpdatePhantomOverlap(offset);
	}
}

// the new type's subject (the car, the boat for type 2, the air subject for 1 and 3)
// is reset and handed from the old camera to the new one (the track preview's subject in track
// preview mode); the old camera's subject position and matrix are kept for the blend. Without a
// blend the racer's markers stop smoothing; the camera settles over four frames.
void GameCamera::SwitchTo(int type)
{
	const unsigned int previous = m_type;
	if (previous == static_cast<unsigned int>(type))
	{
		return;
	}
	SlCameraSubject* subject = m_pSubjectCar;
	m_previousType = previous;
	m_type = static_cast<unsigned int>(type);
	if (type == 1)
	{
		subject = m_pSubjectAir;
	}
	else if (type == 2)
	{
		subject = m_pSubjectBoat;
	}
	else if (type == 3)
	{
		subject = m_pSubjectAir;
	}
	const SlCameraSubject* const oldSubject = m_pCameras[previous]->m_pSubject;
	if (oldSubject != 0)
	{
		m_subjectPosition = oldSubject->m_transform.row[3];
	}
	subject->Reset();
	m_pCameras[m_previousType]->SetSubject(subject, false);
	m_pCameras[m_type]->SetSubject(subject, true);
	bool approvals = false;
	if (GameManager::m_GameConfig.m_pEvent != 0)
	{
		approvals = GameManager::m_GameConfig.m_pEvent->m_nameHash == HASH_ApprovalsViewer;
	}
	if (approvals)
	{
		m_pCameras[m_previousType]->SetSubject(m_pSubjectPreview, false);
		m_pCameras[m_type]->SetSubject(m_pSubjectPreview, true);
	}
	const SlCameraBase* const old = m_pCameras[m_previousType];
	m_previousInfo.m_position = old->m_info.m_position;
	m_previousInfo.m_lookAt = old->m_info.m_lookAt;
	m_previousInfo.m_up = old->m_info.m_up;
	m_previousInfo.m_fov = old->m_info.m_fov;
	m_previousInfo.m_nearClip = old->m_info.m_nearClip;
	m_previousInfo.m_farClip = old->m_info.m_farClip;
	if (m_blendTime == 0.0f)
	{
		RacerMarkers::RacerMarkerService* const markers =
			static_cast<RacerMarkers::RacerMarkerService*>(m_pRacer->m_services.GetService(ServiceHash_RACERMARKERSERVICE));
		if (markers != 0)
		{
			markers->ResetSmoothMarkers();
		}
		// uncapped (not in the original game): a switch without a blend is a cut, drawn at once
		SeWindowManager_SnapCameraNode(m_pCameraNode.Get());
	}
	m_settleCamera = kCamera_TrackSide;
}

void GameCamera::BlendTo(int type, float time)
{
	if (m_type != static_cast<unsigned int>(type))
	{
		m_blendTime = time;
		m_blendLength = time;
		SwitchTo(type);
	}
}

// The racer's camera: the cameras of the 13 types (chase per vehicle, all-star, weapon chase,
// track side, free, orbital, versus, pursuit end, track preview, replay and the game type's
// custom camera, a plain one when it has none), the subjects of the car, plane and boat and the
// approval viewer's, each camera seeing its vehicle's subject (the preview subject in the track
// preview event) and colliding through the shared collision; the chase camera first.
GameCamera::GameCamera(Racer* racer)
{
	m_type = kCamera_Chase;
	m_previousType = kCamera_Chase;
	m_settleDirX = 0.0f;
	m_settleDirZ = 0.0f;
	m_pRacer = racer;
	m_blendTime = 0.0f;
	m_settleCamera = kCamera_TrackSide;
	m_blendLength = 0.0f;
	m_pInfo = 0;
	m_pSettleSubject = 0;
	m_armed = 0;
	m_pCameras[kCamera_Chase] = new (16) GameCameraChase("Camera_Chase", racer, kCamera_Chase);
	m_pCameras[kCamera_Plane] = new (16) GameCameraChase("Camera_Aircraft_Chase", racer, kCamera_Plane);
	m_pCameras[kCamera_Boat] = new (16) GameCameraChase("Camera_Boat", racer, kCamera_Boat);
	m_pCameras[kCamera_AllStar] = new (16) GameCameraChase("Camera_AllStar", racer, kCamera_AllStar);
	m_pCameras[kCamera_Weapon] = new (16) GameCameraChase("Camera_Weapon_Chase", racer, kCamera_Weapon);
	m_pCameras[kCamera_TrackSide] = new (16) TrackSideCamera;
	m_pCameras[kCamera_Free] = new (16) FreeCamera;
	m_pCameras[kCamera_Orbital] = new (16) OrbitalCamera(racer);
	m_pCameras[kCamera_Versus] = new (16) VersusCamera(racer);
	m_pCameras[kCamera_PursuitEnd] = new (16) PursuitEndCamera(racer);
	m_pCameras[kCamera_TrackPreview] = new (16) TrackPreviewCamera;
	m_pCameras[kCamera_Replay] = new (16) ReplayCamera(racer);
	m_pCameras[kCamera_Custom] = RaceHandler::m_pGameType->CreateCustomCamera(racer);
	if (m_pCameras[kCamera_Custom] == 0)
	{
		m_pCameras[kCamera_Custom] = new (16) CustomCamera;
	}
	if (racer != 0)
	{
		m_pSubjectCar = SlPhysicsAllocator::Construct<SlCameraCarSubject>(
			*static_cast<CarPhysics*>(racer->m_models[::eVehicleType_Car].m_pBody));
		m_pSubjectAir = SlPhysicsAllocator::Construct<SlCameraAeroplaneSubject>(
			*static_cast<SlAeroplane*>(racer->m_models[::eVehicleType_Plane].m_pBody));
		m_pSubjectBoat = SlPhysicsAllocator::Construct<SlCameraBoatSubject>(
			*static_cast<BoatPhysics*>(racer->m_models[::eVehicleType_Boat].m_pBody));
		m_pSubjectPreview = SlPhysicsAllocator::Construct<CameraApprovalViewerSubject>(racer);
		m_pSubjectCar->Reset();
		m_pSubjectAir->Reset();
		m_pSubjectBoat->Reset();
		m_pSubjectPreview->Reset();
	}
	else
	{
		m_pSubjectCar = 0;
		m_pSubjectAir = 0;
		m_pSubjectBoat = 0;
		m_pSubjectPreview = 0;
	}
	static_cast<CameraApprovalViewerSubject*>(m_pSubjectPreview)->SetParameters(
		true, false, true, 0.25f, -15.0f, -5.0f, 4.0f, 0.0f, kQuarterPi, 4.0f, -2.0f, 2.0f, 1.0f, 1.0f);
	m_pSubjectCar->m_pOwner = racer;
	m_pSubjectAir->m_pOwner = racer;
	m_pSubjectBoat->m_pOwner = racer;
	m_pSubjectPreview->m_pOwner = racer;
	for (unsigned int type = 0; type < 13; ++type)
	{
		if (type == 1)
		{
			m_pCameras[kCamera_Plane]->SetSubject(m_pSubjectAir, true);
		}
		else if (type == 2)
		{
			m_pCameras[kCamera_Boat]->SetSubject(m_pSubjectBoat, true);
		}
		else if (type == 3)
		{
			m_pCameras[kCamera_AllStar]->SetSubject(m_pSubjectAir, true);
		}
		else
		{
			m_pCameras[type]->SetSubject(m_pSubjectCar, true);
		}
		if (GameConfig_IsApprovalsViewerEvent())
		{
			m_pCameras[type]->SetSubject(m_pSubjectPreview, true);
		}
		m_pCameras[type]->m_pCollision = &m_collision;
	}
	m_collision.m_pCallback = this;
	m_collision.SetName("CameraCollision", "CameraRay");
	m_type = kCamera_Plane;
	m_previousType = kCamera_Chase;
	SwitchTo(kCamera_Chase);
}

void GameCamera::Update(float dt)
{
	int type = static_cast<int>(m_type);
	int blendType = type;
	bool keepRoll = false;
	SlCameraBase* camera = m_pCameras[type];
	if (camera->m_pCollision != 0)
	{
		const unsigned int materials = RacerCollisionListener::GetVehicleInterestedCollisionMaterials(m_pRacer);
		camera->m_pCollision->m_rayCollisionMask = RacerCollisionListener::RemoveIgnoredFlags(materials & ~CollisionMaterial_PassThrough);
	}
	const SlPhysicsManager* const physics = SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager;
	bool run = true;
	if (GameManager::m_GameConfig.m_replayMode == EReplayMode_Playing)
	{
		if (physics->m_running == 0)
		{
			// (the original's 1/60 s an update: the cameras update at every tick)
			dt = SeTickRate::Dt();
		}
	}
	else if (physics->m_running == 0)
	{
		keepRoll = true;
		run = false;
	}
	if (run)
	{
		m_pInfo = &camera->m_info;
		m_pSettleSubject = camera->m_pSubject;
		m_pSubjectCar->Update(dt);
		m_pSubjectAir->Update(dt);
		m_pSubjectBoat->Update(dt);
		const bool preview = GameManager::m_GameConfig.m_pEvent != 0 && GameManager::m_GameConfig.m_pEvent->m_nameHash == HASH_ApprovalsViewer;
		if (preview)
		{
			m_pSubjectPreview->Update(dt);
		}
		if (!(m_blendTime > 0.0f) || !(m_blendLength > 0.0f))
		{
			if (static_cast<int>(m_armed) != 0)
			{
				HandleRespotFreeze(dt);
			}
			else if (preview)
			{
				using namespace SlSimdMath;
				m_pInfo->m_up = m_pSubjectPreview->m_transform.row[1];
				m_pInfo->m_position = m_pSubjectPreview->m_transform.row[3];
				m_pInfo->m_lookAt = SlVec(m_pSubjectPreview->m_transform.row[2]) + SlVec(m_pInfo->m_position);
			}
			else if (type == kCamera_TrackSide)
			{
				TrackSideCamera* const chase = static_cast<TrackSideCamera*>(m_pCameras[kCamera_TrackSide]);
				SlCameraSubject* subject = m_pSubjectAir;
				if ((m_pRacer->m_statusController.m_activeStatusMask & status_AllStar) == 0)
				{
					switch (m_pRacer->m_driveMode)
					{
					case eDriveMode_Car:
						subject = m_pSubjectCar;
						break;
					case eDriveMode_Plane:
						subject = m_pSubjectAir;
						break;
					case eDriveMode_Boat:
						subject = m_pSubjectBoat;
						break;
					}
				}
				chase->SetSubject(subject, false);
				chase->Update(dt);
				const StateBase* const event = m_pRacer->m_stateMachine.m_pCurrent;
				const bool spin = !(RaceHandler::m_eRaceType == eRaceType_Arena || (event != 0 && event->m_id == StateID_BehaviourDisabled));
				if (chase->IsHoldingShot() && spin)
				{
					m_settleCamera = kCamera_TrackSide;
				}
				else
				{
					if (chase->m_timeOnShot == 0.0f)
					{
						const int previous = m_settleCamera;
						const int driveMode = m_pRacer->m_driveMode;
						if (driveMode == eDriveMode_Car)
						{
							m_settleCamera = kCamera_Chase;
						}
						if (m_pRacer->m_driveMode == eDriveMode_Plane)
						{
							m_settleCamera = kCamera_Plane;
						}
						if (m_pRacer->m_driveMode == eDriveMode_Boat)
						{
							m_settleCamera = kCamera_Boat;
						}
						if (!spin)
						{
							chase->m_hold = RandGame.genrand_f32(g_GameCamera_SettleMin, g_GameCamera_SettleMax);
							m_settleDirX = 0.0f;
							m_settleDirZ = 1.0f;
						}
						else
						{
							float x = (RandGame.genrand_u32() & 1) == 0 ? 1.0f : -1.0f;
							float z = (RandGame.genrand_u32() & 1) == 0 ? 1.0f : -1.0f;
							m_settleDirX = x;
							m_settleDirZ = z;
							const float length = sqrtf(x * x + z * z);
							if (length != 0.0f)
							{
								m_settleDirX = x / length;
								m_settleDirZ = z / length;
							}
							chase->m_hold = RandGame.genrand_f32(chase->m_def.m_fMinCutTimeWhenFailed, chase->m_def.m_fMaxCutTimeWhenFailed);
						}
						if (previous != m_settleCamera)
						{
							m_pCameras[m_settleCamera]->m_subjectChanged = 1;
						}
					}
					if (!spin)
					{
						// turn the settle direction round the up axis by dt * pi / 16
						using namespace SlSimdMath;
						SlVector4 settle;
						settle = SlVec(m_settleDirX, 0.0f, m_settleDirZ, 0.0f);
						const float angle = dt * 0.19634955f;
						SlVector4 quat;
						quat = QuaternionAxisAngle(SlVec(g_SlVector4_YAxis), angle * 0.5f);
						SlVec row0;
						SlVec row1;
						SlVec row2;
						QuaternionRows(quat, row0, row1, row2);
						const SlVec v = settle;
						settle = SplatX(v) * row0 + SplatY(v) * row1 + SplatZ(v) * row2;
						m_settleDirX = settle.X();
						m_settleDirZ = settle.Z();
					}
					SlCameraBase* const settle = m_pCameras[m_settleCamera];
					SlCameraSubject* const own = settle->m_pSubject;
					settle->SetSubject(subject, false);
					m_pInfo = &m_pCameras[m_settleCamera]->m_info;
					SlCameraSubject* const settleSubject = m_pCameras[m_settleCamera]->m_pSubject;
					m_pSettleSubject = settleSubject;
					settleSubject->m_twist = m_settleDirX;
					m_pSettleSubject->m_twistTan = m_settleDirZ;
					m_pCameras[m_settleCamera]->Update(dt);
					m_pCameras[m_settleCamera]->SetSubject(own, false);
				}
			}
			else
			{
				m_pCameras[type]->Update(dt);
			}
		}
		else
		{
			const int previous = static_cast<int>(m_previousType);
			if (previous < kCamera_Count && m_pCameras[previous]->m_subjectChanged != 0)
			{
				m_pCameras[previous]->Update(dt);
				m_previousInfo = m_pCameras[static_cast<int>(m_previousType)]->m_info;
			}
			// the blend's start moves with the subject
			using namespace SlSimdMath;
			const SlVec moved = SlVec(m_pSettleSubject->m_transform.row[3]) - SlVec(m_subjectPosition);
			m_previousInfo.m_position = moved + SlVec(m_previousInfo.m_position);
			m_previousInfo.m_lookAt = SlVec(m_previousInfo.m_lookAt) + moved;
			m_subjectPosition = m_pSettleSubject->m_transform.row[3];
			m_pCameras[type]->Update(dt);
			const float t = 1.0f - m_blendTime / m_blendLength;
			m_previousInfo.Blend(m_pCameras[blendType]->m_info, t, m_blendedInfo, 1);
			m_pInfo = &m_blendedInfo;
			m_blendTime -= dt;
		}
	}
	if (m_pInfo == 0 || m_pSettleSubject == 0)
	{
		m_pInfo = &m_pCameras[type]->m_info;
		m_pSettleSubject = m_pCameras[type]->m_pSubject;
	}
	const SlCameraSubject* subjectNode = m_pSettleSubject;
	if (subjectNode != 0 && (subjectNode->m_twist != 0.0f || subjectNode->m_twistTan != 0.0f))
	{
		RacerMarkers::RacerMarkerService* const markers = static_cast<RacerMarkers::RacerMarkerService*>(
			m_pRacer->m_services.GetService(ServiceHash_RACERMARKERSERVICE));
		if (markers != 0)
		{
			markers->ResetSmoothMarkers();
		}
	}
	const SlCameraInfo* const info = m_pInfo;
	const float fov = info->m_fov;
	const float nearPlane = info->m_nearClip;
	SlSimdMath::SlVector4 pos;
	pos = info->m_position;
	SlSimdMath::SlVector4 target;
	target = info->m_lookAt;
	SlSimdMath::SlVector4 up;
	up = info->m_up;
	if (keepRoll && (subjectNode = m_pSettleSubject) != 0)
	{
		float own = 0.0f;
		if (type == 0 || type == 3 || type == 1 || type == 2)
		{
			own = static_cast<SlCameraChase*>(m_pCameras[type])->m_eulerInstance.m_angle;
		}
		float roll = 0.0f;
		const float steerX = subjectNode->m_twist;
		const float steerZ = subjectNode->m_twistTan;
		if (fabsf(steerX) > 0.01f || fabsf(steerZ) > 0.01f)
		{
			roll = atan2f(-steerX, steerZ) + 0.0f;
		}
		roll -= own;
		// the roll about the subject's side axis (its up crossed with its forward, kept square to its
		// up axis for the chase cameras), about the subject's shape centre
		using namespace SlSimdMath;
		const SlVec side = Normalise3(Cross3(SlVec(subjectNode->m_up), SlVec(subjectNode->m_transform.row[2])));
		SlVector4 axis;
		axis = subjectNode->m_transform.row[1];
		if (type == 1 || type == 3)
		{
			const SlVec a = axis;
			axis = Normalise3(a - SplatX(Dot3(a, side)) * side);
		}
		SlVector4 pivot;
		pivot = subjectNode->m_transform.row[3];
		const SlCollisionObject* const owner = subjectNode->m_pCollisionObject;
		if (owner != 0 && owner->m_pShape != 0)
		{
			pivot = owner->m_pShape->m_aabb.m_centre;
		}
		SlVector4 quat;
		quat = QuaternionAxisAngle(SlVec(axis), roll * 0.5f);
		SlVec row0;
		SlVec row1;
		SlVec row2;
		QuaternionRows(quat, row0, row1, row2);
		const SlVec toTarget = SlVec(target) - SlVec(pivot);
		const SlVec u = up;
		up = SplatY(u) * row1 + SplatX(u) * row0 + SplatZ(u) * row2;
		const SlVec toPos = SlVec(pos) - SlVec(pivot);
		pos = SplatY(toPos) * row1 + SplatX(toPos) * row0 + SplatZ(toPos) * row2 + SlVec(pivot);
		target = SplatY(toTarget) * row1 + SplatX(toTarget) * row0 + SplatZ(toTarget) * row2 + SlVec(pivot);
	}
	// look from the position at the target
	using namespace SlSimdMath;
	const SlVec forward = Normalise3(ClearW(SlVec(target) - SlVec(pos)));
	const SlVec right = Normalise3(Cross3(SlVec(up), forward));
	const SlVec view = Normalise3(Cross3(forward, right));
	SeInstanceCameraNode* const node = m_pCameraNode.Get();
	node->m_local.row[0] = right;
	node->m_local.row[1] = view;
	node->m_local.row[2] = forward;
	node->m_local.row[3] = SetW(SlVec(pos), SlVec(cOne));
	node->LocalMatrixChanged();
	m_pCameraNode->m_fov = fov;
	m_pCameraNode->m_nearPlane = nearPlane;
	m_pCameraNode->m_farPlane = 20000.0f;
}
