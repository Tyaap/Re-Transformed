#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/RacingGame/CameraApprovalViewerSubject.h"

#include "MiniMapCamera.h"
#include "MiniMap_functions.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <math.h>

#include "Libraries/Race/Source/GameConfig.h"
#include "SlPhysics/Common/Shared/SlPhysicsArray.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "Libraries/Race/Source/World.h"
#include "Libraries/Race/Source/InstanceNode.h"
#include "Libraries/Race/Source/MiniMapManager.h"
#include "Libraries/Race/Source/MiniMapManager.inl"
#include "MiniMapTrackGen_Full.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "RaceHandler.h"
#include <new>
#include "SlPhysics/Common/Shared/SlBoatPhysics.h"
#include "SlPhysics/Common/Shared/CarPhysics.h"
#include "Libraries/Race/Source/HUDSetup.h"
#include "Race_GameTypeBase.h"
#include "SlPhysics/Common/Shared/SlAeroplane.h"
#include "SlPhysics/Common/Camera/SlCameraAeroplaneSubject.h"
#include "SlPhysics/Common/Camera/SlCameraBoatSubject.h"
#include "SlPhysics/Common/Camera/SlCameraCarSubject.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace MiniMap
{
	void PerspectiveMatrix(SlSimdMath::SlMatrix4& matrix, float fieldOfView, float aspect, float nearPlane, float farPlane)
	{
		using namespace SlSimdMath;
		const float top = nearPlane * tanf(fieldOfView * 0.5f);
		const float halfWidth = top * aspect;
		float right = halfWidth;
		float left = -halfWidth;
		if (g_GameConfig.m_mirrored != 0)
		{
			right = -halfWidth;
			left = halfWidth;
		}
		const float bottom = -top;
		const float invWidth = 1.0f / (right - left);
		const float invHeight = 1.0f / (top - bottom);
		SlVec(invWidth * (nearPlane + nearPlane), 0.0f, 0.0f, 0.0f).Store(matrix.row[0]);
		SlVec(0.0f, invHeight * (nearPlane + nearPlane), 0.0f, 0.0f).Store(matrix.row[1]);
		SlVec(invWidth * (left + right), (bottom + top) * invHeight, farPlane / (nearPlane - farPlane), -1.0f).Store(matrix.row[2]);
		SlVec(0.0f, 0.0f, (nearPlane * farPlane) / (nearPlane - farPlane), 0.0f).Store(matrix.row[3]);
	}

	void OrthographicMatrix(SlSimdMath::SlMatrix4& matrix, float left, float right, float bottom, float top, float nearPlane,
		float farPlane)
	{
		using namespace SlSimdMath;
		if (g_GameConfig.m_mirrored != 0)
		{
			const float swap = left;
			left = right;
			right = swap;
		}
		const float invWidth = 1.0f / (right - left);
		const float invHeight = 1.0f / (top - bottom);

		SlVec(invWidth * 2.0f, 0.0f, 0.0f, 0.0f).Store(matrix.row[0]);
		SlVec(0.0f, invHeight * 2.0f, 0.0f, 0.0f).Store(matrix.row[1]);
		SlVec(0.0f, 0.0f, 1.0f / (nearPlane - farPlane), 0.0f).Store(matrix.row[2]);
		SlVec(-((left + right) * invWidth), -(invHeight * (top + bottom)), nearPlane / (nearPlane - farPlane), 1.0f).Store(matrix.row[3]);
	}

	// a right-handed look-at view matrix (likeliest name: it sits between these helpers and the camera that
	// uses it)
	void LookAtMatrix(SlSimdMath::SlMatrix4& out, const SlSimdMath::SlVector4& eye, const SlSimdMath::SlVector4& target,
		const SlSimdMath::SlVector4& up)
	{
		using namespace SlSimdMath;
		SlSimdMath::SlMatrix4& m = out;
		// each row is stored, then read back to be normalised in place
		ClearW(SlVec(eye) - target).Store(m.row[2]);
		Normalise3(SlVec(m.row[2])).Store(m.row[2]);
		Cross3(SlVec(up), SlVec(m.row[2])).Store(m.row[0]);
		Normalise3(SlVec(m.row[0])).Store(m.row[0]);
		Cross3(SlVec(m.row[2]), SlVec(m.row[0])).Store(m.row[1]);
		Normalise3(SlVec(m.row[1])).Store(m.row[1]);
		m.row[3] = eye;
		const SlVec r0(m.row[0]);
		const SlVec r1(m.row[1]);
		const SlVec r2(m.row[2]);
		const SlVec c12 = Cross3(r1, r2);
		const SlVec c01 = Cross3(r0, r1);
		const SlVec c20 = Cross3(r2, r0);
		const __m128 d = Dot3Splat(r0, c12).m;
		const __m128 r = _mm_rcp_ps(d);
		const __m128 inverse = _mm_sub_ps(_mm_add_ps(r, r), _mm_mul_ps(_mm_mul_ps(d, r), r));
		const SlMat t = Transpose(SlMat(c12, c20, c01, SlVec(m.row[3])));
		const __m128 t0 = t.r[0].m;
		const __m128 t1 = t.r[1].m;
		const __m128 t2 = t.r[2].m;
		SlVec(_mm_mul_ps(inverse, t0)).Store(m.row[0]);
		SlVec(_mm_mul_ps(inverse, t1)).Store(m.row[1]);
		SlVec(_mm_mul_ps(inverse, t2)).Store(m.row[2]);
		m.row[0].W() = 0.0f;
		m.row[1].W() = 0.0f;
		m.row[2].W() = 0.0f;
		const SlVec position(m.row[3]);
		Xor(SlVec(_mm_mul_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(SplatX(position).m, t0), _mm_mul_ps(SplatY(position).m, t1)), _mm_mul_ps(SplatZ(position).m, t2)), inverse)),
			SignMask())
			.Store(m.row[3]);
		m.row[3].W() = 1.0f;
	}

	void MiniMapCamera::Destroy()
	{
		for (int i = 0; i < 3; ++i)
		{
			SlCameraSubject* const subject = m_subjects[i];
			if (subject != 0)
			{
				// destroyed in place, the memory goes back to the physics allocator
				subject->~SlCameraSubject();
				SlPhysicsAllocator::ms_pFreeFunc(subject);
			}
		}
	}

	void MiniMapCamera::BuildProjMatrix()
	{
		if (m_pSetup->m_orthographic != 0)
		{
			float halfSize = m_pSetup->m_orthoSize;
			if (g_GameConfig.m_pTrack != 0)
			{
				halfSize -= g_GameConfig.m_pTrack->m_miniMapZoom;
			}
			OrthographicMatrix(m_projection, -halfSize, halfSize, -halfSize, halfSize,
				m_pSetup->m_nearPlane, m_pSetup->m_farPlane);
			return;
		}
		PerspectiveMatrix(m_projection,
			(m_pSetup->m_fov * kPi / 180.0f), 1.0f,
			m_pSetup->m_nearPlane, m_pSetup->m_farPlane);
	}

	// with a racer and a setup: the subject for the racer's vehicle type (one per type) is updated and followed,
	// the projection rebuilt and the camera updated
	void MiniMapCamera::Update(float dt)
	{
		if (m_pRacer == 0 || m_pSetup == 0)
		{
			return;
		}
		m_subjects[m_pRacer->m_driveMode]->Update(dt);
		if (m_pRacer != 0)
		{
			SetSubject(m_subjects[m_pRacer->m_driveMode], true);
		}
		BuildProjMatrix();
		::SlCameraBase::Update(dt);
	}

	MiniMapCamera::~MiniMapCamera()
	{
	}

	MiniMapCamera::MiniMapCamera() : ::SlCameraBase("MiniMapCamera")
	{
		m_pRacer = 0;
		m_view = g_SlMatrix4_Identity;
		m_projection = g_SlMatrix4_Identity;
		m_pSetup = 0;
		SlSimdMath::SlVec(SlSimdMath::cZAxis).Store(m_up);
		m_subjects[0] = 0;
		m_subjects[1] = 0;
		m_subjects[2] = 0;
	}

// the axis along which the track is longer (x wins only if it is strictly longer than z)
	void MiniMapCamera::GetLongestMapAxis(SlSimdMath::SlVector4& axis) const
	{
		using namespace SlSimdMath;
		const SePtr<MiniMap::InstanceNode > node = RaceHandler::m_pWorld->m_pMiniMapManager->GetInstanceNode();
		if (node.Get() != 0 && node.Get()->m_pTrackGen != 0)
		{
			const MiniMap::MiniMapTrackGen_Full* const track = node.Get()->m_pTrackGen;
			SlVector4 size;
			(SlVec(track->m_boundsMax) - SlVec(track->m_boundsMin)).Store(size);
			if (size.Z() < size.X())
			{
				SlVec(1.0f, 0.0f, 0.0f, 1.0f).Store(axis);
				return;
			}
		}
		SlVec(0.0f, 0.0f, 1.0f, 1.0f).Store(axis);
	}

// The racer to follow: a subject for each of its vehicles, the game type's camera in a game mode that has one (or
// the HUD's), and the subject of the vehicle it is in.
	void MiniMapCamera::SetRacer(Racer* racer)
	{
		m_pRacer = racer;
		void* const carMemory = SlPhysicsAllocator::ms_pAllocateFunc(sizeof(SlCameraCarSubject), 0x10);
		m_subjects[0] = new (carMemory) SlCameraCarSubject(*static_cast<CarPhysics*>(racer->m_models[::eVehicleType_Car].m_pBody));
		void* const boatMemory = SlPhysicsAllocator::ms_pAllocateFunc(sizeof(SlCameraBoatSubject), 0x10);
		m_subjects[2] = new (boatMemory) SlCameraBoatSubject(*static_cast<BoatPhysics*>(racer->m_models[::eVehicleType_Boat].m_pBody));
		void* const planeMemory = SlPhysicsAllocator::ms_pAllocateFunc(sizeof(SlCameraAeroplaneSubject), 0x10);
		m_subjects[1] = new (planeMemory) SlCameraAeroplaneSubject(*static_cast<SlAeroplane*>(racer->m_models[::eVehicleType_Plane].m_pBody));
		if (RaceHandler::m_eRaceType == ::eRaceType_Arena && RaceHandler::m_pGameType != 0)
		{
			m_pSetup = RaceHandler::m_pGameType->SetupMiniMapCam();
		}
		else
		{
			m_pSetup = &GameDatabase::m_HUDSetup->m_miniMap.m_camera;
		}
		if (m_pRacer != 0)
		{
			SetSubject(m_subjects[m_pRacer->m_driveMode], true);
		}
	}

// The view each frame (with a racer, its subject and a setup): the setup's eye offset moved by the
// track's mini map offsets. Not following the racer: the eye and
// target are the setup's points and up is the track's longer axis. Following its position: both
// move with the subject, up is the longer axis or, planar, eases (twice dt) towards the track
// direction flattened onto the ground. Following its rotation too: the offsets are taken along
// the track's up, side and direction and up is the direction. Then the look-at matrix.
	void MiniMapCamera::OnUpdate(float dt)
	{
		using namespace SlSimdMath;
		if (m_pRacer == 0 || &m_pRacer->m_lineTracker.m_location == 0 || m_pSubject == 0 || m_pSetup == 0)
		{
			return;
		}
		const MiniMap::MiniMapSetup::Camera* setup = m_pSetup;
		float offsetX = 0.0f;
		float offsetY = 0.0f;
		float offsetZ = 0.0f;
		const TrackInfo* const track = g_GameConfig.m_pTrack;
		if (track != 0)
		{
			offsetX = track->m_miniMapRoll;
			offsetY = track->m_miniMapZoom;
			offsetZ = track->m_miniMapTilt;
		}
		if (setup->m_followRacerPos == 0)
		{
			offsetX = setup->m_positionX + offsetX;
			offsetY = setup->m_positionY + offsetY;
			offsetZ = setup->m_positionZ + offsetZ;
			SlVec(offsetX, offsetY, offsetZ, 1.0f).Store(&m_info.m_position.X());
			SlVec(setup->m_targetX, setup->m_targetY, setup->m_targetZ, 1.0f).Store(&m_info.m_lookAt.X());
			GetLongestMapAxis(m_info.m_up);
			SetW(SlVec(m_info.m_position), SlVec(cOne)).Store(&m_info.m_position.X());
			SetW(SlVec(m_info.m_lookAt), SlVec(cOne)).Store(&m_info.m_lookAt.X());
		}
		else if (setup->m_followRacerRot == 0)
		{
			SlVector4 target;
			SlVec(m_pSubject->m_transform.row[3]).Store(&target.X());
			target.X() = target.X() + setup->m_targetX;
			target.Y() = target.Y() + setup->m_targetY;
			target.Z() = target.Z() + setup->m_targetZ;
			SlVector4 eye;
			SlVec(target).Store(&eye.X());
			eye.X() = setup->m_positionX + offsetX + eye.X();
			eye.Y() = setup->m_positionY + offsetY + eye.Y();
			eye.Z() = setup->m_positionZ + offsetZ + eye.Z();
			if (setup->m_followRacerRotPlanar != 0)
			{
				SlVector4 direction;
				SlVec(cZAxis).Store(&direction.X());
				m_pRacer->m_lineTracker.m_location.GetTrackDir(&direction);
				const float rate = dt + dt;
				const SlVec along = SlVec(direction);
				const SlVec up = along - Dot3Splat(along, SlVec(cYAxis)) * SlVec(cYAxis);
				m_up = SlVector4(up);
				(SlVec::Splat(rate) * (up - SlVec(m_info.m_up)) + SlVec(m_info.m_up)).Store(&m_info.m_up.X());
			}
			else
			{
				GetLongestMapAxis(m_info.m_up);
			}
			SlVec(target).Store(&m_info.m_lookAt.X());
			SlVec(eye).Store(&m_info.m_position.X());
		}
		else
		{
			SlVector4 up;
			SlVector4 side;
			SlVector4 direction;
			SlVec(cXAxis).Store(&up.X());
			SlVec(cYAxis).Store(&side.X());
			SlVec(cZAxis).Store(&direction.X());
			const NavRacingLineLocation& location = m_pRacer->m_lineTracker.m_location;
			location.GetTrackSide(&up);
			m_pRacer->m_lineTracker.m_location.GetTrackUp(&side);
			m_pRacer->m_lineTracker.m_location.GetTrackDir(&direction);
			setup = m_pSetup;
			offsetX = setup->m_positionX + offsetX;
			offsetY = setup->m_positionY + offsetY;
			offsetZ = setup->m_positionZ + offsetZ;
			const SlVec target = SlVec::Splat(setup->m_targetX) * SlVec(up) + SlVec(m_pSubject->m_transform.row[3]) + SlVec::Splat(setup->m_targetY) * SlVec(side)
				+ SlVec::Splat(setup->m_targetZ) * SlVec(direction);
			const SlVec eye = SlVec::Splat(offsetX) * SlVec(up) + target + SlVec::Splat(offsetY) * SlVec(side) + SlVec::Splat(offsetZ) * SlVec(direction);
			SlVec(direction).Store(&m_info.m_up.X());
			target.Store(&m_info.m_lookAt.X());
			eye.Store(&m_info.m_position.X());
		}
		LookAtMatrix(m_view, m_info.m_position, m_info.m_lookAt, m_info.m_up);
	}
}
