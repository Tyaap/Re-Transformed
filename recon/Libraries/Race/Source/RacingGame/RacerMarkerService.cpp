#include "Libraries/Race/Source/GameDatabase.h"
#include "CollisionTypes.h"
#include "Libraries/Race/Source/GameInfo.h"
#include "Libraries/Race/Source/HUDSetup.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "RacerCollisionListener.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "SlPhysics/Common/Shared/SlCollisionWorldClasses.h"
#include "SlPhysics/Common/SlXML.h"
#include "Libraries/Race/Source/GenHashTable_GameHashes.h"
#include "HudMsgParam.h"
#include "RacerMarkerSetup.h"
#include "RacerMarkerService.h"
#include "ScreenMarkerBase.h"
#include "SlPhysics/Common/SlBodyClass.h"
#include "SlPhysics/Common/SlCollisionObjectClasses.h"
#include "SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SlMaths/Common/SlMathUtils.h"
#include "SlPhysics/Common/SlPhysicsManagerClass.h"
#include "SlMaths/Common/SlMatrixStack.h"
#include "SlMaths/Common/SlSimd.h"
#include "CameraManager.h"
#include "Libraries/Race/Source/Inventory.h"
#include "Race_GameTypeBase.h"
#include "Libraries/Race/Source/Race_GameType_HotLap.h"
#include "RacerNavMarker.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "SeRender/Common/SeCamera.h"
#include "SeRender/Common/SeWindow.h"
#include "WarningIndicatorService.h"
#include "WeaponLauncherManager.h"
#include "Libraries/Race/Source/WeaponManager.h"
#include "WeaponObject.h"
#include "WeaponObject_Blast.h"
#include "Libraries/Race/Source/World.h"
#include "Libraries/Race/Source/HUDManager.h"
#include "SeCore/Common/SePtr.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "Libraries/Race/Source/GameModeInformation.h"
#include "Libraries/Race/Source/GenHashTable_ServiceHashes.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "eVehicleTypes.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <math.h>
#include <string.h>
#include <malloc.h>
#include <algorithm>
#include <float.h>
#include "SeCore/Common/SeTickRate.h"

// The service that draws the name / weapon markers over the other racers: ten name tags and four
// navigation markers, worked out here each update and sent to the HUD by message. The setup is a
// part of GameDatabase::m_HUDSetup (one GameMode block for arenas, one for races).
//
// Guessed names: kMode_*, the helper functions without an original symbol, and the members marked as guessed in
// ScreenMarkerBase.h. Working out where a marker goes on screen, and sending the markers to the HUD.

// The part of the screen the markers stay inside (normalised device coordinates, x y width
// height; the width and height are the safe ratio 0.085 taken off both sides).
struct RacerMarkerSafeArea
{
	float m_left;
	float m_bottom;
	float m_width;
	float m_height;
};

float RacerMarkers_DistanceScale(float distance);  // 0x00888D40

float g_RacerMarkerService_fadeRate = 2.5f;  // 0x00BA7634 2.5, how fast the markers fade

RacerMarkerSafeArea g_RacerMarkers_SafeArea = { -0.915f, -0.915f, 1.83f, 1.83f };  // 0x00BA778C
float g_RacerMarkers_RotateSpeed = kTwoPi;  // 0x00BA779C  2 pi
float g_RacerMarkers_BlendSpeed = 3.0f;  // 0x00BA77A0  3
float g_RacerMarkers_SmoothSpeed = 4.0f;  // 0x00BA77A4  4

float RacerMarkers::RacerMarkerService::GetSafeRatio()
{
	return 0.085f;
}

void RacerMarkers::RacerMarkerService::ResetSmoothMarkers()
{
	m_nameTags[0].m_resetSmooth = 1;
	m_nameTags[1].m_resetSmooth = 1;
	m_nameTags[2].m_resetSmooth = 1;
	m_nameTags[3].m_resetSmooth = 1;
	m_nameTags[4].m_resetSmooth = 1;
	m_nameTags[5].m_resetSmooth = 1;
	m_nameTags[6].m_resetSmooth = 1;
	m_nameTags[7].m_resetSmooth = 1;
	m_nameTags[8].m_resetSmooth = 1;
	m_nameTags[9].m_resetSmooth = 1;
	m_navTags[0].m_resetSmooth = 1;
	m_navTags[1].m_resetSmooth = 1;
	m_navTags[2].m_resetSmooth = 1;
	m_navTags[3].m_resetSmooth = 1;
}

void RacerMarkers::RacerMarkerSetup::GameMode::Serialise(SlXMLAttribute* parent, unsigned int flags, const char* name)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, name, flags, 1);
	SlXML::AccessBool(group, "Show_Weapons", &m_showWeapons, flags);
	SlXML::AccessF32(group, "WeaponFlashTime", &m_weaponFlashTime, flags, 0.0f, 5.0f, 0.01f);
	SlXML::AccessBool(group, "CheckOcclusion", &m_checkOcclusion, flags);
	SlXML::AccessBool(group, "HideNamesOnLockon", &m_hideNamesOnLockon, flags);
	SlXML::AccessF32(group, "StartDisableTime", &m_startDisableTime, flags, 0.0f, 30.0f, 0.1f);
	SlXML::AccessU32(group, "MaxMarkersToShowInFront", &m_maxMarkersToShowInFront, flags, 0, 10);
	SlXML::AccessU32(group, "MaxNamesToShowBehind", &m_maxNamesToShowBehind, flags, 0, 10);
	SlXML::AccessF32(group, "DisplayRange", &m_displayRange, flags, 0.0f, 1000.0f, 1.0f);
}

void RacerMarkers::RacerMarkerService::Reset()
{
	memset(m_nameTags, 0, sizeof(m_nameTags));
	memset(m_navTags, 0, sizeof(m_navTags));
	m_resetHud = 1;
	m_occlusionTick = 0;
	m_frameUpdate = 0;
	m_suppressed = 0;
	ResetSmoothMarkers();
	m_canTarget[0] = 1;
	m_canTarget[1] = 1;
	m_canTarget[2] = 1;
	m_canTarget[3] = 1;
	m_canTarget[4] = 1;
	m_canTarget[5] = 1;
	m_canTarget[6] = 1;
	m_canTarget[7] = 1;
	m_canTarget[8] = 1;
	m_canTarget[9] = 1;
	m_weaponFlashTimer = 0.0f;
}

void RacerMarkers::RacerMarkerService::InitialiseService()
{
	if (m_initialised == 0)
	{
		const RacerMarkers::RacerMarkerSetup* const setup = &GameDatabase::m_HUDSetup->m_racerMarkers;
		m_pSetup = setup;
		m_initialised = setup != 0;
		SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world.Add(&m_occlusionRay);
	}
	m_gameMode = 1;
	if (RaceHandler::m_eRaceType == eRaceType_Arena)
	{
		m_gameMode = 0;
	}
	Reset();
}

void RacerMarkers::RacerMarkerSetup::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "Name_Markers", flags, 1);
	SlXML::AccessGap(group, "MarkerSize", flags);
	SlXML::AccessF32(group, "m_fIconScale", &m_fIconScale, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "m_fIconScale4_Player", &m_fIconScale4_Player, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "m_fNameDisplayScale", &m_fNameDisplayScale, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "m_fMarkerScaleMin", &m_fMarkerScaleMin, flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessF32(group, "m_fMarkerScaleMax", &m_fMarkerScaleMax, flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessF32(group, "m_fMarkerScaleDistMax", &m_fMarkerScaleDistMax, flags, 0.0f, 2000.0f, 1.0f);
	SlXML::AccessU32(group, "m_uNumScaleSteps", &m_uNumScaleSteps, flags, 0, 5);
	SlXML::AccessF32(group, "m_fMarkerScalePower", &m_fMarkerScalePower, flags, 1.0f, 10.0f, 0.01f);
	SlXML::AccessGap(group, "TargetOffset", flags);
	SlXML::AccessF32(group, "TargetOffset", &m_targetOffset, flags, 0.0f, 10.0f, 0.01f);
	m_modes[1].Serialise(group, flags, "Race");
	m_modes[0].Serialise(group, flags, "Arenas");
}

// (not in the original: in the draw group the markers are placed at each display frame instead: RacerMarkers_FrameUpdate)
void RacerMarkers::RacerMarkerService::UpdateService(float dt)
{
	if (SeTickRate::g_hudPerFrame == 0)
	{
		Update(dt);
		return;
	}
	// (at every tick, the service updating at each: SeTickRate::UpdateEndStamp, so the frames between the ticks
	// place the markers too)
	m_frameUpdate = SeTickRate::UpdateEndStamp();
}

// The sort order of the screen markers (racer markers, incoming weapons): by depth.
bool MarkerDepthComparer(const HUD::ScreenMarkerBase* const& first, const HUD::ScreenMarkerBase* const& second)
{
	return first->m_depth < second->m_depth;
}

// Pushes a direction out to the edge of the -1..1 square: through the angle's tangents, unless it
// already lies on an axis.
void RacerMarkers_PushToViewEdge(float& x, float& y)
{
	const float length = sqrtf(y * y + x * x);
	const float nx = x / length;
	const float cosX = static_cast<float>(nx < -1.0 ? -1.0 : (nx > 1.0 ? 1.0 : nx));
	const float ny = y / length;
	const float cosY = static_cast<float>(ny < -1.0 ? -1.0 : (ny > 1.0 ? 1.0 : ny));
	if (cosX <= -1.0f || cosX >= 1.0f)
	{
		x = x < 0.0f ? -1.0f : 1.0f;
	}
	else if (cosY <= -1.0f || cosY >= 1.0f)
	{
		y = y < 0.0f ? -1.0f : 1.0f;
	}
	else
	{
		const float tanX = tanf(length > 0.0f ? acosf(cosX) : 0.0f);
		const float edgeX = tanX != 0.0f ? 1.0f / tanX : x;
		const float tanY = tanf(length > 0.0f ? acosf(cosY) : 0.0f);
		const float edgeY = tanY != 0.0f ? 1.0f / tanY : y;
		x = edgeX < -1.0f ? -1.0f : (edgeX > 1.0f ? 1.0f : edgeX);
		y = edgeY < -1.0f ? -1.0f : (edgeY > 1.0f ? 1.0f : edgeY);
	}
}

// Eases a marker from where it was to where it now is. While on screen it moves straight there; off
// screen it swings around the middle of the view, so that it runs along the edge.
void RacerMarkers::RacerMarkerService::UpdateSmoothPosition(float dt, HUD::ScreenMarkerBase& marker)
{
	if (marker.m_resetSmooth != 0)
	{
		marker.m_resetSmooth = 0;
		marker.m_smoothBlend = 1.0f;
	}
	else
	{
		int onScreen = 0;
		float target = 0.0f;
		if (fabsf(marker.m_x) < 1.0f && fabsf(marker.m_y) < 1.0f)
		{
			onScreen = 1;
			target = 1.0f;
		}
		SlMoveTowards(&marker.m_smoothBlend, target, g_RacerMarkers_SmoothSpeed * dt);
		float blend = g_RacerMarkers_BlendSpeed * dt * (1.0f - marker.m_smoothBlend) + marker.m_smoothBlend;
		blend = blend < 0.0f ? 0.0f : (1.0f < blend ? 1.0f : blend);
		if (onScreen != 0)
		{
			marker.m_x = (marker.m_x - marker.m_lastX) * blend + marker.m_lastX;
			marker.m_y = blend * (marker.m_y - marker.m_lastY) + marker.m_lastY;
		}
		else
		{
			const SlSimdMath::SlVec from = SlSimdMath::Normalise3(SlSimdMath::SlVec(marker.m_lastX, marker.m_lastY, 0.0f, 0.0f));
			const SlSimdMath::SlVec to = SlSimdMath::Normalise3(SlSimdMath::SlVec(marker.m_x, marker.m_y, 0.0f, 0.0f));
			float cosAngle = SlSimdMath::Dot3(to, from).X();
			const SlSimdMath::SlVector4 cross(SlSimdMath::Cross3(from, to));
			const float sign = 0.0f > cross.Z() ? -1.0f : 1.0f;
			cosAngle = cosAngle < -1.0f ? -1.0f : (1.0f < cosAngle ? 1.0f : cosAngle);
			SlSimdMath::SlMatrixStack::PushUnitMatrix();
			const float angle = acosf(cosAngle) * sign;
			SlSimdMath::SlMatrixStack::RotateZ(-angle * blend);
			SlSimdMath::SlMatrix4 rotation;
			SlSimdMath::SlMatrixStack::GetMatrix(&rotation);
			SlSimdMath::SlMatrixStack::PopMatrix();
			SlSimdMath::SlVector4 swung(SlSimdMath::TransformNormal(from, rotation));
			RacerMarkers_PushToViewEdge(swung.X(), swung.Y());
			marker.m_x = swung.X();
			marker.m_y = swung.Y();
		}

		float turn = marker.m_rotation - marker.m_lastRotation;
		if (turn > static_cast<double>(kPi))
		{
			turn = marker.m_rotation - static_cast<float>(marker.m_lastRotation + static_cast<double>(kTwoPi));
		}
		if (turn < -static_cast<double>(kPi))
		{
			turn = marker.m_rotation - static_cast<float>(marker.m_lastRotation - static_cast<double>(kTwoPi));
		}
		marker.m_rotation = turn * dt * g_RacerMarkers_RotateSpeed + marker.m_lastRotation;
	}

	marker.m_lastX = marker.m_x;
	marker.m_lastY = marker.m_y;
	marker.m_lastRotation = marker.m_rotation;

	const float x = g_RacerMarkers_SafeArea.m_left > marker.m_x ? g_RacerMarkers_SafeArea.m_left
		: (g_RacerMarkers_SafeArea.m_left + g_RacerMarkers_SafeArea.m_width < marker.m_x ? g_RacerMarkers_SafeArea.m_left + g_RacerMarkers_SafeArea.m_width : marker.m_x);
	marker.m_x = x;
	const float y = g_RacerMarkers_SafeArea.m_bottom > marker.m_y ? g_RacerMarkers_SafeArea.m_bottom
		: (g_RacerMarkers_SafeArea.m_bottom + g_RacerMarkers_SafeArea.m_height < marker.m_y ? g_RacerMarkers_SafeArea.m_bottom + g_RacerMarkers_SafeArea.m_height : marker.m_y);
	marker.m_y = y;
}

// The eased position, moved from -1..1 to the 0..1 the HUD draws in.
void RacerMarkers::RacerMarkerService::SmoothAndClampPositions(float dt, HUD::ScreenMarkerBase& marker)
{
	UpdateSmoothPosition(dt, marker);
	marker.m_x = marker.m_x * 0.5f + 0.5f;
	marker.m_y = marker.m_y * 0.5f + 0.5f;
}

// Each marker's opacity and fade move towards their targets at the given speeds.
void RacerMarkers::RacerMarkerService::UpdateOpacities(float dt, HUD::ScreenMarkerBase** markers, int count, float fadeOut, float fadeIn)
{
	for (int i = 0; i < count; ++i)
	{
		HUD::ScreenMarkerBase* const marker = markers[i];
		if (marker->m_alpha > marker->m_targetAlpha)
		{
			const float value = marker->m_alpha - dt * fadeOut;
			marker->m_alpha = marker->m_targetAlpha < value ? value : marker->m_targetAlpha;
		}
		else if (marker->m_alpha < marker->m_targetAlpha)
		{
			const float value = dt * fadeIn + marker->m_alpha;
			marker->m_alpha = marker->m_targetAlpha > value ? value : marker->m_targetAlpha;
		}
		if (marker->m_fade > marker->m_targetFade)
		{
			const float value = marker->m_fade - dt * fadeOut;
			marker->m_fade = marker->m_targetFade < value ? value : marker->m_targetFade;
		}
		else if (marker->m_fade < marker->m_targetFade)
		{
			const float value = dt * fadeIn + marker->m_fade;
			marker->m_fade = marker->m_targetFade > value ? value : marker->m_targetFade;
		}
	}
}

RacerMarkers::RacerMarkerSetup::RacerMarkerSetup()
{
	m_uNumScaleSteps = 0;
	m_targetOffset = 1.5f;
	m_modes[0].m_maxMarkersToShowInFront = 0;
	m_modes[0].m_maxNamesToShowBehind = 0;
	m_fIconScale4_Player = 0.87f;
	m_modes[0].m_checkOcclusion = 0;
	m_modes[0].m_showWeapons = 0;
	m_fMarkerScaleMin = 0.4f;
	m_fMarkerScaleMax = 1.0f;
	m_fMarkerScaleDistMax = 200.0f;
	m_fMarkerScalePower = 4.0f;
	m_fIconScale = 0.8f;
	m_fNameDisplayScale = 0.5f;
	m_modes[0].m_startDisableTime = 1.0f;
	m_modes[0].m_displayRange = 0.0f;
}

RacerMarkers::RacerMarkerService::RacerMarkerService()
	: m_pRacer(0)
	, m_initialised(0)
{
	m_showLaps = 0;
	m_useLaps = 0;
	Reset();
}

RacerMarkers::RacerMarkerService::~RacerMarkerService()
{
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world.Remove(&m_occlusionRay);
}

// Whether something solid lies between the two points: one racer's marker is checked per update.
int RacerMarkers::RacerMarkerService::CheckOcclusion(const Racer&, const SlSimdMath::SlVector4& from, const SlSimdMath::SlVector4& to)
{
	static const float k_WANTED_MAX_LENGTH = 100.0f;
	static SlCollisionRayCastResult resList[10];

	SlSimdMath::SlVector4 direction;
	(SlSimdMath::SlVec(to) - SlSimdMath::SlVec(from)).Store(direction);
	float range = SlSimdMath::Sqrt(SlSimdMath::LengthSq3(SlSimdMath::SlVec(direction))).X() / 10.0f;
	if (range < k_WANTED_MAX_LENGTH)
	{
		range = k_WANTED_MAX_LENGTH;
	}
	m_occlusionRay.SetResultPointers(resList, 10);
	const unsigned int mask = RacerCollisionListener::GetVehicleInterestedCollisionMaterials(m_pRacer);
	m_occlusionRay.RayCast(from, direction, CollisionTypes_World | CollisionTypes_Racer | CollisionTypes_Boat | CollisionTypes_Plane, 0, 1, range, mask);
	for (unsigned int i = 0; i < m_occlusionRay.m_numHits; ++i)
	{
		const SlCollisionRayCastResult& result = m_occlusionRay.m_pResults[i];
		if (result.m_hit != 0)
		{
			if ((result.m_pObject->m_userFlags & kBodyUser_Vehicle) == 0)
			{
				if ((mask & RacerCollisionListener::RemoveIgnoredFlags(result.m_material[0])) != 0)
				{
					return 1;
				}
			}
			else if (result.m_pObject == m_pRacer->GetPhysicsBody())
			{
				return 1;
			}
		}
	}
	return 0;
}

// whether a screen position is strictly inside the safe area
int RacerMarkers_IsInsideSafeArea(float x, float y)
{
	const float right = g_RacerMarkers_SafeArea.m_left + g_RacerMarkers_SafeArea.m_width;
	const float top = g_RacerMarkers_SafeArea.m_bottom + g_RacerMarkers_SafeArea.m_height;
	return x > g_RacerMarkers_SafeArea.m_left && x < right && y > g_RacerMarkers_SafeArea.m_bottom && y < top;
}

// Where a world position falls in the view: x and y in -1..1 and the rotation of the arrow pointing
// at it. A position behind the camera is projected through a view turned upright around the viewer,
// so that its marker still points the right way. Returns whether it is in front of the camera.
// (not in the original: the camera's matrices given apart from its node, so a name tag can be projected again with the
// camera as a display frame draws it: RacerMarkers_FrameShift)
struct RacerMarkers_CameraView
{
	const SlSimdMath::SlMatrix4* m_world;
	const SlSimdMath::SlMatrix4* m_view;
	const SlSimdMath::SlMatrix4* m_projection;
	const SlSimdMath::SlMatrix4* m_viewProjection;
};

static int ConvertWorldPosToScreen(const RacerMarkers_CameraView& camera, const SlSimdMath::SlVector4& viewerPos, const SlSimdMath::SlVector4& worldPos, HUD::ScreenMarkerBase& marker, unsigned int clampToView, const SlSimdMath::SlVector4& up, unsigned int keepAbove)
{
	using namespace SlSimdMath;
	const SlVec cameraPos(camera.m_world->row[3]);
	const SlVec forward(camera.m_world->row[2]);
	const float viewerAlong = Dot3(SlVec(viewerPos) - cameraPos, forward).X();
	const float worldAlong = Dot3(SlVec(worldPos) - cameraPos, forward).X();
	int between = 0;
	if (worldAlong > 0.0f && worldAlong < viewerAlong)
	{
		between = 1;
	}

	const SlVec world(worldPos);
	const SlVec wx = SplatX(world);
	const SlVec wy = SplatY(world);
	const SlVec wz = SplatZ(world);
	SlVector4 clip;
	const SlMatrix4& viewProjection = *camera.m_viewProjection;
	((wy * viewProjection.row[1] + wx * viewProjection.row[0])
		+ (wz * viewProjection.row[2] + SlVec(viewProjection.row[3]))).Store(clip);

	if (0.0f >= clip.Z())
	{
		SlMatrix4 view;
		const SlMatrix4& cameraView = *camera.m_view;
		InverseAffine(view, SlMat(SlVec(cameraView.row[0]), SlVec(cameraView.row[1]), SlVec(cameraView.row[2]), SlVec(cameraView.row[3])));
		const SlVec side = Cross3(SlVec(up), SlVec(view.row[2]));
		SlVec a;
		SlVec b;
		SlVec c;
		if (0.01f < LengthSq3(side).X())
		{
			const SlVec upward = Cross3(side, SlVec(up));
			const SlVec third = Cross3(upward, side);
			a = Normalise3(side);
			b = Normalise3(third);
			c = Normalise3(upward);
		}
		else
		{
			a = SlVec(view.row[0]);
			b = SlVec(view.row[1]);
			c = SlVec(view.row[2]);
		}
		float offset = Dot3(SlVec(view.row[3]) - SlVec(viewerPos), b).X();
		if (offset < 0.0)
		{
			offset = 0.0f;
		}
		const SlVec newPos = b * offset + SlVec(viewerPos);
		InverseAffine(view, SlMat(a, b, c, newPos));

		const SlMatrix4& projection = *camera.m_projection;
		const SlVec v0(view.row[0]);
		const SlVec v1(view.row[1]);
		const SlVec v2(view.row[2]);
		const SlVec v3(view.row[3]);
		const SlVec m0 = (SplatZ(v0) * projection.row[2] + SplatX(v0) * projection.row[0]) + (SplatW(v0) * projection.row[3] + SplatY(v0) * projection.row[1]);
		const SlVec m1 = (SplatZ(v1) * projection.row[2] + SplatX(v1) * projection.row[0]) + (SplatW(v1) * projection.row[3] + SplatY(v1) * projection.row[1]);
		const SlVec m2 = (SplatZ(v2) * projection.row[2] + SplatX(v2) * projection.row[0]) + (SplatW(v2) * projection.row[3] + SplatY(v2) * projection.row[1]);
		const SlVec m3 = (SplatZ(v3) * projection.row[2] + SplatX(v3) * projection.row[0]) + (SplatW(v3) * projection.row[3] + SplatY(v3) * projection.row[1]);
		((wx * m0 + wy * m1) + (wz * m2 + m3)).Store(clip);
	}

	const float w = clip.W();
	float screenX = (w < 0.0f ? -1.0f : 1.0f) * clip.X() / w;
	float screenY = -clip.Y() * (w < 0.0f ? -1.0f : 1.0f) / w;
	const int inX = (screenX >= -1.0f && screenX <= 1.0f);
	int inY = (screenY >= -1.0f && screenY <= 1.0f);

	unsigned int clamp;
	if (0.0f > clip.Z())
	{
		clamp = 1;
		if (keepAbove != 0)
		{
			if (inX != 0)
			{
				const float a = fabsf(screenX);
				const float lowest = 0.01f > 1.0f - (a < 0.0f ? 0.0f : (a > 1.0f ? 1.0f : a)) ? 0.01f : 1.0f - (a < 0.0f ? 0.0f : (a > 1.0f ? 1.0f : a));
				if (lowest > screenY)
				{
					screenY = lowest;
				}
			}
			float limit = fabsf(screenX);
			limit = limit > 1.0f ? limit : 1.0f;
			if (-limit > screenY)
			{
				screenY = -limit;
			}
			else if (limit < screenY)
			{
				screenY = limit;
			}
			inY = (screenY >= -1.0f && screenY <= 1.0f);
		}
	}
	else
	{
		clamp = clampToView;
	}

	const int onScreen = (inX != 0 && inY != 0);
	if ((clamp != 0 && onScreen != 0) || (between != 0 && onScreen == 0))
	{
		RacerMarkers_PushToViewEdge(screenX, screenY);
	}
	if (g_GameConfig.m_mirrored != 0)
	{
		screenX = screenX * -1.0f;
	}
	marker.m_x = screenX;
	marker.m_y = screenY;

	float rotation = kPi;
	if (RacerMarkers_IsInsideSafeArea(screenX, screenY) == 0 || 0.0f > clip.Z())
	{
		const float dy = screenY * 0.5f + 0.5f - 0.5f;
		const float dx = screenX * 0.5f + 0.5f - 0.5f;
		rotation = static_cast<float>(atan2(static_cast<double>(dy), static_cast<double>(dx)));
		rotation = static_cast<float>(rotation + static_cast<double>(kHalfPi));
	}
	marker.m_rotation = rotation;
	if (static_cast<double>(kTwoPi) < rotation)
	{
		marker.m_rotation = static_cast<float>(rotation - static_cast<double>(kTwoPi));
	}
	return 0.0f < clip.Z();
}

// Not in the original: the markers placed at each display frame (the draw group: RacerMarkers_FrameUpdate). The
// camera is the window's as the frame draws it (SeWindowManager_FrameCamera), and the racers are where the frame
// draws them: their newest physics step's position moved back along their velocity by the time the frame is behind
// it (as Track::FramePositions has them). The occlusion ray, one racer's a 60 Hz tick as the original cast it, is
// cast on the first frame after each 60 Hz tick.
namespace
{
	struct RacerMarkers_FrameView
	{
		const SeInstanceCameraNode* m_pCamera;  // the camera the frame's matrices stand for (0: none)
		SlSimdMath::SlMatrix4 m_world;
		SlSimdMath::SlMatrix4 m_view;
		SlSimdMath::SlMatrix4 m_projection;
		SlSimdMath::SlMatrix4 m_viewProjection;
	};
	RacerMarkers_FrameView g_RacerMarkers_frameView;
	unsigned int g_RacerMarkers_inFrame = 0;    // 1 while RacerMarkers_FrameUpdate runs
	unsigned int g_RacerMarkers_newTick = 1;    // 1 on the first frame after a 60 Hz tick (and outside the frames)
	unsigned int g_RacerMarkers_frameUpdate = 0;

	// a position of the racer's moved to where the frame draws it (unmoved outside the frames, and for a ghost)
	SlSimdMath::SlVector4 RacerMarkers_Drawn(const SlSimdMath::SlVector4& position, Racer* racer)
	{
		if ((g_RacerMarkers_inFrame == 0 && SeTickRate::g_inFrameUpdate == 0) || racer == 0 || racer->GetPhysicsBody() == 0)
		{
			return position;
		}
		float behind = (1.0f - SeTickRate::g_alpha) / static_cast<float>(SeTickRate::g_rate);
		const float most = 1.0f / static_cast<float>(SeTickRate::kBaseRate);
		behind = behind < 0.0f ? 0.0f : (behind > most ? most : behind);
		const SlSimdMath::SlVector4 velocity(racer->GetLinVelocity());
		return SlSimdMath::SlVector4(position.X() - velocity.X() * behind, position.Y() - velocity.Y() * behind,
			position.Z() - velocity.Z() * behind, position.W());
	}

	// the camera's world matrix as the frame draws it, else the node's
	const SlSimdMath::SlMatrix4& RacerMarkers_CameraWorld(const SeInstanceCameraNode* camera)
	{
		return (g_RacerMarkers_inFrame != 0 && camera == g_RacerMarkers_frameView.m_pCamera) ? g_RacerMarkers_frameView.m_world : camera->m_world;
	}
}

SlSimdMath::SlVector4 RacerMarkers_DrawnPosition(Racer* racer)
{
	return RacerMarkers_Drawn(racer->GetPhysPosition(), racer);
}

// (at a display frame, through the camera as the frame draws it)
static int ConvertWorldPosToScreen(SeInstanceCameraNode* camera, const SlSimdMath::SlVector4& viewerPos, const SlSimdMath::SlVector4& worldPos, HUD::ScreenMarkerBase& marker, unsigned int clampToView, const SlSimdMath::SlVector4& up, unsigned int keepAbove)
{
	const RacerMarkers_FrameView& frame = g_RacerMarkers_frameView;
	if (g_RacerMarkers_inFrame != 0 && camera == frame.m_pCamera)
	{
		const RacerMarkers_CameraView view = { &frame.m_world, &frame.m_view, &frame.m_projection, &frame.m_viewProjection };
		++SeTickRate::g_statHudExact;
		return ConvertWorldPosToScreen(view, viewerPos, worldPos, marker, clampToView, up, keepAbove);
	}
	const RacerMarkers_CameraView view = { &camera->m_world, &camera->m_View, &camera->m_Projection, &camera->m_View_Projection };
	return ConvertWorldPosToScreen(view, viewerPos, worldPos, marker, clampToView, up, keepAbove);
}

void RacerMarkers_FrameUpdate(float dt)
{
	if (RaceHandler::m_ppCar == 0 || RaceHandler::m_pWorld == 0 || RaceHandler::m_pWorld->m_pCameraManager == 0)
	{
		return;
	}
	g_RacerMarkers_newTick = g_RacerMarkers_frameUpdate != SeTickRate::g_slowUpdates ? 1u : 0u;
	g_RacerMarkers_frameUpdate = SeTickRate::g_slowUpdates;
	g_RacerMarkers_inFrame = 1;
	for (int i = 0; i < RaceHandler::m_iNumCarsInRace; ++i)
	{
		Racer* const racer = RaceHandler::m_ppCar[i];
		if (racer == 0)
		{
			continue;
		}
		RacerMarkers::RacerMarkerService* const markers =
			static_cast<RacerMarkers::RacerMarkerService*>(racer->m_services.GetService(ServiceHash_RACERMARKERSERVICE));
		if (markers == 0 || markers->m_frameUpdate != SeTickRate::g_slowUpdates)
		{
			continue;
		}
		// the frame's camera of the racer's window (none: the camera node's, as the tick left it)
		RacerMarkers_FrameView& frame = g_RacerMarkers_frameView;
		frame.m_pCamera = 0;
		const SePtr<SeGraphNode> viewport = RaceHandler::m_pWorld->m_pCameraManager->GetViewportForRacer(racer);
		const SeWindowNode* const window = static_cast<const SeWindowNode*>(viewport.Get());
		if (window != 0 && window->m_pCamera.Get() != 0 &&
			SeWindowManager_FrameCamera(window, frame.m_world, frame.m_view, frame.m_projection, frame.m_viewProjection))
		{
			frame.m_pCamera = window->m_pCamera.Get();
		}
		markers->Update(dt);
	}
	g_RacerMarkers_inFrame = 0;
	g_RacerMarkers_newTick = 1;
}

// How far a position lies outside the view, 0..1: the worse of the angles off the camera's forward
// axis around up (against half the horizontal field of view) and around right (against half the
// vertical one), each running out at 90 degrees.
static float RacerMarkers_CalcEdgeFade(const SlSimdMath::SlVector4& worldPos, SeInstanceCameraNode* camera)
{
	using namespace SlSimdMath;
	const SlMatrix4& cameraWorld = RacerMarkers_CameraWorld(camera);
	const SlVec d = SlVec(worldPos) - SlVec(cameraWorld.row[3]);
	const float halfV = camera->GetViewFov() * 0.5f;  // (the original: m_fov)
	const float halfH = camera->m_aspect * halfV;

	const SlVec upAxis(cameraWorld.row[1]);
	const SlVec forward(cameraWorld.row[2]);
	const SlVec n1 = Normalise3(d - Dot3Splat(upAxis, d) * upAxis);
	const float dot1 = Dot3(forward, n1).X();
	const float c1 = -1.0f > dot1 ? -1.0f : (1.0f < dot1 ? 1.0f : dot1);
	float deg1 = static_cast<float>(acos(c1));
	deg1 = static_cast<float>(deg1 * static_cast<double>(kRadiansToDegrees));
	float t1 = 0.0f;
	if (deg1 > 90.0f)
	{
		t1 = 1.0f;
	}
	else if (halfH < deg1 && halfH < 90.0)
	{
		t1 = (deg1 - halfH) / (90.0f - halfH);
	}

	const SlVec rightAxis(cameraWorld.row[0]);
	const SlVec n2 = Normalise3(d - Dot3Splat(rightAxis, d) * rightAxis);
	const float dot2 = Dot3(forward, n2).X();
	const float c2 = -1.0f > dot2 ? -1.0f : (1.0f < dot2 ? 1.0f : dot2);
	float deg2 = static_cast<float>(acos(c2));
	deg2 = static_cast<float>(deg2 * static_cast<double>(kRadiansToDegrees));
	float t2 = 0.0f;
	if (deg2 > 90.0f)
	{
		t2 = 1.0f;
	}
	else if (halfV < deg2 && 90.0 > halfV)
	{
		t2 = (deg2 - halfV) / (90.0f - halfV);
	}
	return t2 < t1 ? t1 : t2;
}

int RacerMarkers::RacerMarkerService::CalculateScreenPositions(float, HUD::ScreenMarkerBase& marker, SeInstanceCameraNode* camera, const SlSimdMath::SlVector4& pos, Racer* racer)
{
	const SePtr<SeInstanceNode> node = racer->GetNode();
	const unsigned int keepAbove = racer->m_driveMode != eDriveMode_Plane;
	const SlSimdMath::SlVector4* const viewer = &static_cast<SeInstanceTransformNode*>(node.Get())->m_local.row[3];
	return ConvertWorldPosToScreen(camera, *viewer, pos, marker, 0, *racer->GetTrackUp(), keepAbove);
}

// One racer's (or ghost's) name tag: its place on screen, its size by distance, what it shows.
void RacerMarkers::RacerMarkerService::UpdateNameTag(int index, float dt, const SlSimdMath::SlMatrix4* matrix, Racer* target, NavRacingLineTracker*, const SePtr<SeInstanceCameraNode>& camera, unsigned int flag, float& minDepth, float& maxDepth, unsigned int lockOns)
{
	using namespace SlSimdMath;
	HUD::NameTagParams& tag = m_nameTags[index];
	tag.m_numLockOns = lockOns;
	// (not in the original: at a display frame, the target and the viewer where the frame draws them)
	SlVector4 worldPos;
	(SlVec::Splat(m_pSetup->m_targetOffset) * SlVec(*m_pRacer->GetTrackUp()) + SlVec(RacerMarkers_Drawn(matrix->row[3], target))).Store(worldPos);
	SlVector4 viewerPos;
	{
		const SePtr<SeInstanceNode> node = m_pRacer->GetNode();
		viewerPos = RacerMarkers_Drawn(static_cast<SeInstanceTransformNode*>(node.Get())->m_local.row[3], m_pRacer);
	}

	SlVector4 rel;
	(SlVec(worldPos) - SlVec(viewerPos)).Store(rel);
	float d = Sqrt(LengthSq3(SlVec(rel))).X();
	d = d > 0.0f ? d : -d;

	const float distMax = m_pSetup->m_fMarkerScaleDistMax;
	const float ratio = distMax > 0.0f ? d / distMax : 1.0f;
	const float clamped = ratio < 0.0f ? 0.0f : (ratio > 1.0f ? 1.0f : ratio);
	const float power = m_pSetup->m_fMarkerScalePower;
	const float inverse = 1.0f - clamped;
	float v = 1.0f - pow(inverse, power);
	if (m_pSetup->m_uNumScaleSteps != 0)
	{
		const float step = 1.0f / static_cast<float>(m_pSetup->m_uNumScaleSteps);
		const float r = step * (floor(v / step) + 1.0f);
		v = r < 0.0f ? 0.0f : (r > 1.0f ? 1.0f : r);
	}
	const float scale = v * m_pSetup->m_fMarkerScaleMin + m_pSetup->m_fMarkerScaleMax * (1.0f - v);

	int result;
	{
		SeInstanceCameraNode* const cameraNode = camera.Get();
		const SlVector4* const up = m_pRacer->GetTrackUp();
		result = ConvertWorldPosToScreen(cameraNode, viewerPos, worldPos, tag, 0, *up, flag);
	}
	const float absX = fabsf(tag.m_x);
	const float absY = fabsf(tag.m_y);
	const int onScreen = (absX < 1.0f && absY < 1.0f);
	UpdateSmoothPosition(dt, tag);
	tag.m_x = tag.m_x * 0.5f + 0.5f;
	tag.m_y = tag.m_y * 0.5f + 0.5f;
	tag.m_pViewRacer = m_pRacer;
	tag.m_pRacer = target;
	tag.m_depth = result == 0 ? -d : d;
	tag.m_scale = scale;
	tag.m_iconScale = m_pSetup->m_fIconScale;
	if (m_showLaps != 0 && target != 0)
	{
		tag.m_lives = target->m_pRacerStats->m_lives;
		tag.m_maxLives = target->m_pRacerStats->m_startLives;
		tag.m_showLifeBar = m_useLaps;
	}
	else
	{
		tag.m_lives = 0;
		tag.m_maxLives = 0;
	}
	tag.m_spin = target != 0 ? target->m_hitTimer1 : 3.4028235e37f;
	tag.m_fadeIn = target != 0 ? target->m_statusController.m_activeStatusMask & status_Immune : 0;
	tag.m_targetFade = scale > m_pSetup->m_fNameDisplayScale ? 1.0f : 0.0f;
	// x is tested twice and y never.
	const float faded = fabsf(tag.m_x);
	if (faded >= 1.0f || faded >= 1.0f)
	{
		tag.m_targetFade = 0.0f;
	}
	const WeaponObject* const weapon = RaceHandler::m_pWorld->m_pWeaponManager->FindExistingWeapon(target, kWPN_BLAST);
	tag.m_locked = (weapon != 0 && weapon->m_pBlast->m_state == WeaponObject_Blast::StateType_Boost);

	const float range = m_pSetup->m_modes[m_gameMode].m_displayRange;
	const int show = (range <= 0.0f || d <= range || tag.m_numLockOns != 0) ? 1 : 0;
	if (target == 0 || m_pSetup->m_modes[m_gameMode].m_showWeapons == 0)
	{
		tag.m_weapon = -1;
	}
	else
	{
		Inventory* const inventory = static_cast<Inventory*>(target->m_services.GetService(ServiceHash_INVENTORY));
		WeaponLauncherBase* const launcher = inventory != 0 ? inventory->GetCurrentWeaponLauncher() : 0;
		tag.m_weapon = launcher != 0 ? launcher->GetWeaponType(0) : -1;
	}
	tag.m_allstar = target != 0 ? target->m_statusController.m_activeStatusMask & status_AllStar : 0;
	if (tag.m_allstar != 0)
	{
		tag.m_weapon = -1;
	}
	tag.m_visible = 1;
	tag.m_targetAlpha = show != 0 ? 1.0f : 0.0f;
	if (onScreen == 0 || m_pSetup->m_modes[m_gameMode].m_checkOcclusion == 0 || tag.m_pRacer == 0)
	{
		tag.m_occluded = 0;
	}
	else if (m_occlusionTick == static_cast<unsigned int>(tag.m_pRacer->m_index) && g_RacerMarkers_newTick != 0)
	{
		// (a display frame casts it on the first frame after a 60 Hz tick: as many as the original)
		SeInstanceCameraNode* const cameraNode = camera.Get();
		const SlVec position(cameraNode->m_world.row[3]);
		SlVector4 from;
		(SlVec::Splat(cameraNode->m_nearPlane) * SlVec(cameraNode->m_world.row[2]) + position).Store(from);
		tag.m_occluded = CheckOcclusion(*m_pRacer, from, worldPos);
	}
	if (tag.m_occluded != 0)
	{
		tag.m_targetAlpha = 0.0f;
	}
	if (tag.m_depth < minDepth)
	{
		minDepth = tag.m_depth;
	}
	if (tag.m_depth > maxDepth)
	{
		maxDepth = tag.m_depth;
	}
}

// All the name tags of this view: the other racers, then in time trials the ghosts.
void RacerMarkers::RacerMarkerService::UpdateNameTags(float dt, const SePtr<SeInstanceCameraNode>& camera, unsigned int flag)
{
	const float timer = m_weaponFlashTimer - dt;
	m_weaponFlashTimer = timer;
	if (timer < 0.0f)
	{
		const float flash = m_pSetup->m_modes[m_gameMode].m_weaponFlashTime;
		m_weaponFlashTimer = flash + flash;
	}

	int count = RaceHandler::m_iNumActiveRacers;
	int* const targeted = static_cast<int*>(_alloca(count * sizeof(int)));
	for (int i = 0; i < count; ++i)
	{
		unsigned int found = 0;
		Racer* const racer = (RaceHandler::m_ppCar == 0 || i < 0 || i >= RaceHandler::m_iNumCarsInRace) ? 0 : RaceHandler::m_ppCar[i];
		WeaponObject* weapon;
		RaceHandler::m_pWorld->m_pWeaponManager->GetClosestWeaponsTargetedAtPlayer(racer, &weapon, 1, found);
		targeted[i] = 0;
		if (m_pRacer != racer)
		{
			for (unsigned int j = 0; j < found; ++j)
			{
				if (targeted[i] != 0)
				{
					break;
				}
				targeted[i] = (&weapon)[j]->m_pOwnerRacer == m_pRacer;
			}
		}
	}

	const WarningIndicatorService* const warning = static_cast<WarningIndicatorService*>(m_pRacer->m_services.GetService(ServiceHash_WARNINGINDICATOR));
	const int lockedOn = (warning != 0 && warning->m_incomingLockOn != 0);
	const int started = RaceHandler::m_RaceTime.m_fTime >= m_pSetup->m_modes[m_gameMode].m_startDisableTime;
	float minDepth = FLT_MAX;
	float maxDepth = -FLT_MAX;

	for (int i = 0; i < count; ++i)
	{
		HUD::NameTagParams& tag = m_nameTags[i];
		Racer* const racer = (RaceHandler::m_ppCar == 0 || i < 0 || i >= RaceHandler::m_iNumCarsInRace) ? 0 : RaceHandler::m_ppCar[i];
		unsigned int show = (racer != 0 && racer != m_pRacer && (racer->m_statusController.m_activeStatusMask & (status_Ghost | status_Eliminated)) == 0 && m_canTarget[i] != 0
			&& started != 0 && (m_pRacer->m_statusController.m_activeStatusMask & status_Eliminated) == 0);
		if (RaceHandler::m_pGameType != 0)
		{
			RaceHandler::m_pGameType->GetRacerMarkerEnabled(m_pRacer->m_index, i, m_pRacer->m_view, show);
		}
		if (show != 0)
		{
			const SlSimdMath::SlMatrix4* matrix;
			{
				const SePtr<SeInstanceNode> node = racer->GetNode();
				matrix = &static_cast<SeInstanceTransformNode*>(node.Get())->m_local;
			}
			UpdateNameTag(i, dt, matrix, racer, &racer->m_lineTracker, camera, flag, minDepth, maxDepth, targeted[i]);
		}
		else
		{
			tag.m_pRacer = racer;
			tag.m_depth = FLT_MAX;
			tag.m_numLockOns = 0;
			tag.m_alpha = 0.0f;
			tag.m_targetAlpha = 0.0f;
		}
		if ((lockedOn != 0 && m_pSetup->m_modes[m_gameMode].m_hideNamesOnLockon != 0) || m_suppressed != 0)
		{
			tag.m_targetAlpha = 0.0f;
		}
	}

	const unsigned int game = RaceHandler::m_pCurrentGame->m_mode;
	if ((game == HASH_HotLap || game == HASH_HotLapWT) && count < 10)
	{
		Race_GameTypeHotLap* const hotlap = static_cast<Race_GameTypeHotLap*>(RaceHandler::m_pGameType);
		if (hotlap != 0)
		{
			if (hotlap->GetSpectreActive(m_pRacer) != 0)
			{
				const SlSimdMath::SlMatrix4 matrix = hotlap->GetSpectreMatrix(m_pRacer);
				const char* const name = hotlap->GetSpectreName(m_pRacer);
				RacerInfo* const info = hotlap->GetSpectreRacerInfo(m_pRacer);
				m_nameTags[count].m_pRacerInfo = info;
				m_nameTags[count].m_driveMode = static_cast<eDriveMode>(hotlap->GetSpectreVehicleMode(m_pRacer));
				UpdateNameTag(count, dt, &matrix, 0, &hotlap->m_spectreTracker, camera, flag, minDepth, maxDepth, 0);
				const HUD::MsgParam message[3] = { HUD::MsgParam(count), HUD::MsgParam(info), HUD::MsgParam(name) };
				RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_NAME_TAGS_SET_VALUES, m_pRacer->m_view, message, 3);
				++count;
			}
			if (hotlap->GetSpectreStaffActive(m_pRacer) != 0)
			{
				const SlSimdMath::SlMatrix4 matrix = hotlap->GetSpectreStaffMatrix(m_pRacer);
				const char* const name = hotlap->GetSpectreStaffName(m_pRacer);
				RacerInfo* const info = hotlap->GetSpectreStaffRacerInfo(m_pRacer);
				m_nameTags[count].m_pRacerInfo = info;
				UpdateNameTag(count, dt, &matrix, 0, &hotlap->m_spectreTracker, camera, flag, minDepth, maxDepth, 0);
				const HUD::MsgParam message[3] = { HUD::MsgParam(count), HUD::MsgParam(info), HUD::MsgParam(name) };
				RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_NAME_TAGS_SET_VALUES, m_pRacer->m_view, message, 3);
				++count;
			}
			if (hotlap->GetSpectreLeaderboardActive(m_pRacer) != 0)
			{
				const SlSimdMath::SlMatrix4 matrix = hotlap->GetSpectreLeaderboardMatrix(m_pRacer);
				const char* const name = hotlap->GetSpectreLeaderboardName(m_pRacer);
				RacerInfo* const info = hotlap->GetSpectreLeaderboardRacerInfo(m_pRacer);
				m_nameTags[count].m_pRacerInfo = info;
				UpdateNameTag(count, dt, &matrix, 0, &hotlap->m_spectreTracker, camera, flag, minDepth, maxDepth, 0);
				const HUD::MsgParam message[3] = { HUD::MsgParam(count), HUD::MsgParam(info), HUD::MsgParam(name) };
				RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_NAME_TAGS_SET_VALUES, m_pRacer->m_view, message, 3);
				++count;
			}
		}
	}

	HUD::ScreenMarkerBase* sorted[10];
	for (int i = 0; i < count; ++i)
	{
		sorted[i] = &m_nameTags[i];
	}
	std::sort(sorted, sorted + count, MarkerDepthComparer);
	UpdateSumoToolDetph(sorted, count);

	HUD::NameTagParams* sortedTags[10];
	for (int i = 0; i < count; ++i)
	{
		sortedTags[i] = &m_nameTags[i];
	}
	std::sort(sortedTags, sortedTags + count, MarkerDepthComparer);
	UpdateDepthBasedTargetOpacities(sortedTags, count);

	UpdateOpacities(dt, sorted, count, g_RacerMarkerService_fadeRate, g_RacerMarkerService_fadeRate);
	if (g_RacerMarkers_newTick != 0)
	{
		m_occlusionTick = (m_occlusionTick + 1) % static_cast<unsigned int>(RaceHandler::m_iNumActiveRacers * 2);
	}

	const HUD::MsgParam message[2] = { HUD::MsgParam(m_nameTags), HUD::MsgParam(count) };
	RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_NAME_TAGS_SET_PARAMS, m_pRacer->m_view, message, 0);
}

// The navigation markers: up to four of the five targets of the racer's RacerNavMarker service.
void RacerMarkers::RacerMarkerService::UpdateNavMarkers(float dt, const SePtr<SeInstanceCameraNode>& camera, unsigned int flag)
{
	using namespace SlSimdMath;
	const int started = RaceHandler::m_RaceTime.m_fTime >= m_pSetup->m_modes[m_gameMode].m_startDisableTime;
	unsigned int count = 0;
	RacerNavMarker* const nav = static_cast<RacerNavMarker*>(m_pRacer->m_services.GetService(ServiceHash_RACERNAVMARKER));
	if (nav != 0)
	{
		float minDepth = FLT_MAX;
		float maxDepth = -FLT_MAX;
		if (started != 0 && (m_pRacer->m_statusController.m_activeStatusMask & status_Eliminated) == 0)
		{
			for (unsigned int i = 0; i < 5; ++i)
			{
				if (nav->IsEnabled(i) != 0)
				{
					HUD::NavTagParams& tag = m_navTags[count];
					SlVector4 position;
					position = nav->m_targets[i];
					const float distance = Sqrt(LengthSq3(SlVec(position) - SlVec(m_pRacer->GetPhysicsBody()->m_shapeTransform.row[3]))).X();
					float edge = 1.0f;
					if (nav->m_edgeFade[i] != 0)
					{
						edge = RacerMarkers_CalcEdgeFade(position, camera.Get());
					}
					float scale = 1.0f;
					if (nav->m_distanceScaled[i] != 0)
					{
						scale = RacerMarkers_DistanceScale(distance);
					}
					scale = nav->m_scales[i] * scale;
					{
						const SePtr<SeInstanceNode> node = m_pRacer->GetNode();
						SeInstanceCameraNode* const cameraNode = camera.Get();
						const SlVector4* const up = m_pRacer->GetTrackUp();
						ConvertWorldPosToScreen(cameraNode, RacerMarkers_Drawn(static_cast<SeInstanceTransformNode*>(node.Get())->m_local.row[3], m_pRacer), position, tag, nav->m_clampToView[i], *up, flag);
					}
					UpdateSmoothPosition(dt, tag);
					tag.m_x = tag.m_x * 0.5f + 0.5f;
					tag.m_y = tag.m_y * 0.5f + 0.5f;
					tag.m_pViewRacer = m_pRacer;
					tag.m_depth = distance;
					tag.m_scale = scale;
					tag.m_targetFade = 1.0f;
					tag.m_targetAlpha = edge;
					tag.m_colour = nav->m_colours[i];
					tag.m_icon = nav->m_icons[i];
					if (nav->m_justEnabled[i] != 0)
					{
						tag.m_alpha = 0.0f;
						nav->m_justEnabled[i] = 0;
					}
					if (tag.m_depth < minDepth)
					{
						minDepth = tag.m_depth;
					}
					if (maxDepth < tag.m_depth)
					{
						maxDepth = tag.m_depth;
					}
					++count;
					if (count >= 4)
					{
						break;
					}
				}
			}
			if (count != 0)
			{
				HUD::ScreenMarkerBase* markers[4];
				for (unsigned int i = 0; i < count; ++i)
				{
					markers[i] = &m_navTags[i];
				}
				std::sort(markers, markers + count, MarkerDepthComparer);
				UpdateSumoToolDetph(markers, count);
				UpdateOpacities(dt, markers, count, g_RacerMarkerService_fadeRate, g_RacerMarkerService_fadeRate);
				const HUD::MsgParam message[2] = { HUD::MsgParam(m_navTags), HUD::MsgParam(static_cast<int>(count)) };
				RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_NAV_TAGS_SET_PARAMS, m_pRacer->m_view, message, 0);
				return;
			}
		}
	}
	RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_NAV_TAGS_HIDE, m_pRacer->m_view, 0, 0);
}

void RacerMarkers::RacerMarkerService::Update(float dt)
{
	if (m_pRacer == 0 || m_initialised == 0 || m_pRacer->m_view == Racer::kNoView)
	{
		return;
	}
	if (m_resetHud != 0)
	{
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_NAME_TAGS_SHOW, m_pRacer->m_view, 0, 0);
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_NAV_TAGS_SHOW, m_pRacer->m_view, 0, 0);
		m_resetHud = 0;
	}
	const SePtr<SeGraphNode> viewport = RaceHandler::m_pWorld->m_pCameraManager->GetViewportForRacer(m_pRacer);
	if (viewport.Get() != 0)
	{
		const SePtr<SeInstanceCameraNode> camera = static_cast<const SeWindowNode*>(viewport.Get())->m_pCamera;
		if (camera.Get() != 0)
		{
			const unsigned int flag = m_pRacer->m_driveMode != eDriveMode_Plane;
			UpdateNameTags(dt, camera, flag);
			UpdateNavMarkers(dt, camera, flag);
		}
	}
}

// A marker's scale from its distance: 1 up to 50 metres, easing down to a half at 300.
float RacerMarkers_DistanceScale(float distance)
{
	float ratio = SlUnitRatio(distance, 50.0f, 300.0f);
	if (ratio < 0.0f)
	{
		ratio = 0.0f;
	}
	else
	{
		ratio = SlUnitRatio(distance, 50.0f, 300.0f);
		if (ratio > 1.0f)
		{
			ratio = 1.0f;
		}
	}
	const float fade = 1.0f - static_cast<float>(pow(static_cast<double>(1.0f - ratio), 2.5));
	return fade * 0.5f + (1.0f - fade);
}

// The depth order of a marker list, as a float in each marker for the HUD to read back.
void RacerMarkers::RacerMarkerService::UpdateSumoToolDetph(HUD::ScreenMarkerBase** markers, int count)
{
	for (int i = 0; i < count; ++i)
	{
		markers[i]->m_sortIndex = static_cast<float>(i);
	}
}

// Only so many markers may show in front of the view and behind it: the nearest ones win, except a
// racer locked on to the player always stays. tags is sorted by depth, the near side from the first
// positive depth upwards, the far side from there downwards. Time trials allow three of each.
void RacerMarkers::RacerMarkerService::UpdateDepthBasedTargetOpacities(HUD::NameTagParams** tags, int count)
{
	unsigned int maxFront = m_pSetup->m_modes[m_gameMode].m_maxMarkersToShowInFront;
	unsigned int maxBehind = m_pSetup->m_modes[m_gameMode].m_maxNamesToShowBehind;
	const unsigned int game = RaceHandler::m_pCurrentGame->m_mode;
	if (game == HASH_HotLap || game == HASH_HotLapWT)
	{
		maxFront = 3;
		maxBehind = 3;
	}

	int first = -1;
	unsigned int shown = 0;
	for (int i = 0; i < count; ++i)
	{
		HUD::NameTagParams* const tag = tags[i];
		if (tag->m_depth > 0.0f)
		{
			if (first == -1)
			{
				first = i;
			}
			if ((shown < maxFront && tag->m_targetAlpha > 0.0f) || maxFront == 0)
			{
				++shown;
			}
			else if (tag->m_numLockOns == 0)
			{
				tag->m_targetAlpha = 0.0f;
			}
		}
	}

	shown = 0;
	for (int i = first; i > 0; --i)
	{
		HUD::NameTagParams* const tag = tags[i - 1];
		if (tag->m_depth < 0.0f)
		{
			if ((shown < maxBehind && tag->m_targetAlpha > 0.0f) || maxBehind == 0)
			{
				++shown;
			}
			else if (tag->m_numLockOns == 0)
			{
				tag->m_targetAlpha = 0.0f;
			}
		}
	}
}
