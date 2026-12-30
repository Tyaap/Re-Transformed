#include "SlPhysics/Common/SlXML.h"
#include "WarningIndicatorService.h"
#include "Libraries/Race/Source/Inventory.h"
#include "Libraries/Race/Source/ServiceList.h"
#include "Libraries/Race/Source/User.h"
#include "Libraries/Race/Source/Racer.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/HUDSetup.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "CameraManager.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "Libraries/Race/Source/World.h"
#include "RacerMarkerService.h"
#include "GameAudioManager.h"
#include "SeRender/Common/SeCamera.h"
#include "Libraries/Race/Source/WeaponManager.h"
#include "WeaponObject.h"
#include "WeaponObject_Rocket.h"
#include "WeaponObject_RCHomingMissile.h"
#include "Libraries/Race/Source/HUDManager.h"
#include "HudMsgParam.h"
#include "ScreenMarkerBase.h"
#include "SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/GenHashTable_ServiceHashes.h"
#include "SeRender/Common/SeWindow.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include "SeCore/Common/SeTickRate.h"
#include "SeRender/Common/SeEntity.h"
#include <string.h>
#include <math.h>
#include <algorithm>
#include "Libraries/Race/Source/GenHashTable_TextHashes.h"

// The service keeps eight warning markers for the racer it belongs to. Reset clears them and the shinobi and blocking state.
// GetFreeMarker reuses the marker of the same weapon (or, without one, of the same racer), else takes the first dead one.
// UpdateBlockingTutorial teaches the air evasion tutorial first and then, while a blockable weapon is in the first slot,
// the blocking tutorial (human players only, not in arena races).
// InitialiseService takes the warning setup from the HUD setup once and resets. SetShinobiWarning and SetBlockingWarning
// set the shinobi warning positions and modes; the constructor looks up the incoming warning sound.
// One marker's place on the screen and its look: the angle from the view's centre, the signed distance, the stepped scale
// between the setup's limits, its fade and flash.
// The incoming warnings of the owner's view: the screen centre is the owner half a metre above the track (projected by the
// view's camera). The weapons closest to the owner get a free marker each (raised by the setup's height): their icon by weapon
// type, flashing within blocking distance; a rocket that can still be cancelled or a chasing homing missile asks for the
// blocking tutorial. The shinobi warnings (the racer of the same index) take a marker too. The markers are sorted by depth and
// faded; in front of the view they are numbered from 1 in that order, behind it counted back from the first one in front. The
// nearest shown marker is the one the HUD points at (its arrow turned round); a new nearest weapon or shinobi plays the incoming
// sound.

class Message;

namespace
{
	const unsigned int kNumMarkers = 8;
	const float kTutorialTime = 6.0f;

	const unsigned int kShinobiMode_Blocking = 2;

	const float kNoMarker = 3.4028235e37f;     // a tenth of FLT_MAX
	const unsigned int kShinobiIcon_Mode1 = HASH_HUD_Map_Shinobi_Disk_tga;
	const unsigned int kShinobiIcon = DESC_Ball_Red_White;
}

extern const int g_WarningIndicator_IconIndex[40] = {
	4, -1, 4, 7, 4, -1, 4, -1,
	-1, 0, -1, 0, 0, -1, 0, -1,
	15, 12, 12, -1, -1, 14, 3, 2,
	5, 5, 10, -1, -1, -1, 6, 6,
	8, 1, -1, -1, 4, 9, 11, 13
};  // 0x00A34F88 (by weapon type, -1: none)
extern const unsigned int g_WarningIndicator_IconHashes[16] = {
	HASH_HUD_Weapon_Ice_tga, HASH_HUD_Weapon_Charge_tga, HASH_HUD_Weapon_Shield_tga, HASH_HUD_Weapon_Boost_tga,
	HASH_HUD_Weapon_Homing_tga, HASH_HUD_Weapon_Mine_tga, DESC_Weapon_Drone, DESC_Weapon_Hornet,
	HASH_HUD_Weapon_UFO_tga, HASH_HUD_Weapon_Arrow_tga, HASH_HUD_Weapon_Firework_tga, DESC_Weapon_Glove_Faded,
	HASH_HUD_Weapon_Twister_tga, HASH_HUD_Weapon_Pursuit_tga, DESC_Weapon_Star,
	HASH_Droplets_Weapon_Lock_Exclamation_tga
};  // 0x00A35028

void WarningIndicatorService::Reset()
{
	m_numIncoming = 0;
	m_soundWeapon = 0;
	m_blockWeapon = 0;
	m_incomingLockOn = 0;
	for (unsigned int i = 0; i < 10; ++i)
	{
		m_shinobiModes[i] = 0;
	}
	memset(m_markers, 0, sizeof(m_markers));
	for (unsigned int i = 0; i < kNumMarkers; ++i)
	{
		m_markers[i].m_resetSmooth = 1;
	}
}

void WarningIndicatorService::InitialiseService()
{
	if (m_hasSetup == 0)
	{
		WarningIndicatorSetup* const setup = &GameDatabase::m_HUDSetup->m_warningIndicator;
		m_pSetup = setup;
		m_hasSetup = setup != 0 ? 1u : 0u;
	}
	Reset();
}

HUD::WarningIndicatorParams* WarningIndicatorService::GetFreeMarker(WeaponObject* weapon, Racer* racer)
{
	HUD::WarningIndicatorParams* marker = 0;
	for (unsigned int i = 0; i < kNumMarkers; ++i)
	{
		if (weapon != 0)
		{
			if (m_markers[i].m_pWeapon == weapon)
			{
				marker = &m_markers[i];
				break;
			}
		}
		else if (racer != 0 && m_markers[i].m_pRacer == racer)
		{
			marker = &m_markers[i];
			break;
		}
	}
	if (marker == 0)
	{
		for (unsigned int i = 0; i < kNumMarkers; ++i)
		{
			if (m_markers[i].m_alpha <= 0.0f && m_markers[i].m_targetAlpha <= 0.0f)
			{
				marker = &m_markers[i];
				break;
			}
		}
		if (marker == 0)
		{
			return 0;
		}
	}
	if (marker->m_alpha == 0.0f)
	{
		marker->m_scale = 1.0f;
		marker->m_resetSmooth = 1;
	}
	marker->m_targetAlpha = 1.0f;
	marker->m_targetFade = 1.0f;
	marker->m_pViewRacer = m_pOwner;
	marker->m_pRacer = racer;
	return marker;
}

void WarningIndicatorService::SetBlockingWarning(int on, const SlSimdMath::SlVector4& position)
{
	m_shinobiModes[0] = on != 0 ? kShinobiMode_Blocking : 0u;
	m_shinobiPositions[0] = position;
}

void WarningIndicatorService::SetShinobiWarning(unsigned int index, unsigned int on, const SlSimdMath::SlVector4& position)
{
	m_shinobiModes[index] = on != 0 ? 1u : 0u;
	m_shinobiPositions[index] = position;
}

// the setup defaults
WarningIndicatorSetup::WarningIndicatorSetup()
{
	m_mFHeightOffset = 1.0f;
	m_mUNumScaleSteps = 0;
	m_mFMarkerScaleMin = 0.3f;
	m_mFMarkerScaleMax = 1.0f;
	m_mFMarkerScalePower = 4.0f;
	m_mFMarkerScaleDistMax = 200.0f;
	m_mFMarkerGlobalScale = 1.0f;
	m_mFMarkerIconScale = 1.3f;
	m_mFMaxDistance = 200.0f;
	m_mFGameModeFlashDistance = 50.0f;
	m_mFFlashSpeed = 0.25f;
	m_mFDropletScaleSize = 0.0f;
}

void WarningIndicatorSetup::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "Warnings", flags, 0);
	SlXML::AccessF32(group, "m_fHeightOffset", &m_mFHeightOffset, flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessF32(group, "m_fMarkerScaleMin", &m_mFMarkerScaleMin, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "m_fMarkerScaleMax", &m_mFMarkerScaleMax, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "m_fMarkerScaleDistMax", &m_mFMarkerScaleDistMax, flags, 0.0f, 1000.0f, 5.0f);
	SlXML::AccessF32(group, "m_fMarkerScalePower", &m_mFMarkerScalePower, flags, 1.0f, 5.0f, 0.01f);
	SlXML::AccessF32(group, "m_fMaxDistance", &m_mFMaxDistance, flags, 0.0f, 1000.0f, 5.0f);
	SlXML::AccessU32(group, "m_uNumScaleSteps", &m_mUNumScaleSteps, flags, 0, 5);
	SlXML::AccessF32(group, "m_fMarkerGlobalScale", &m_mFMarkerGlobalScale, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "m_fMarkerIconScale", &m_mFMarkerIconScale, flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessF32(group, "m_fDropletScaleSize", &m_mFDropletScaleSize, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessGap(group, "Flash", flags);
	SlXML::AccessF32(group, "m_fGameModeFlashDistance", &m_mFGameModeFlashDistance, flags, 0.0f, 1000.0f, 5.0f);
	SlXML::AccessF32(group, "m_fFlashSpeed", &m_mFFlashSpeed, flags, 0.0f, 3.0f, 0.01f);
}

WarningIndicatorService::WarningIndicatorService()
{
	m_pOwner = 0;
	m_hasSetup = 0;
	Reset();
	m_incomingSound = SlAudio_Wwise::GetIDFromString("Play_Incoming");
}

WarningIndicatorService::~WarningIndicatorService()
{
}

void WarningIndicatorService::UpdateBlockingTutorial()
{
	const int control = m_pOwner->m_control;
	::User* const user = m_pOwner->m_pUser;
	if (control == EControlType_AI || control == EControlType_RemoteAI || control == EControlType_Remote ||
		user == 0 || RaceHandler::m_eRaceType == eRaceType_Arena ||
		static_cast<unsigned char>(user->m_tutorialShown) != 0xFF)
	{
		return;
	}
	if (user->HasPassedTutorial(TUTORIAL_EVASION_AIR) == 0)
	{
		m_pOwner->m_pUser->ActivateTutorial(TUTORIAL_EVASION_AIR, kTutorialTime, 1);
		return;
	}
	if (m_pOwner->m_pUser->HasPassedTutorial(TUTORIAL_BLOCKING) != 0)
	{
		return;
	}
	const Inventory* const inventory = static_cast<const Inventory*>(m_pOwner->m_services.GetService(ServiceHash_INVENTORY));
	if (inventory == 0)
	{
		return;
	}
	switch (inventory->GetWeaponInSlot(0))
	{
	case kWPN_NON_HOMING_ROCKET:
	case kWPN_WATER_ICE_CANNON:
	case kWPN_AIR_ICE_CANNON:
	case kWPN_MINE:
	case kWPN_FIREWORK:
	case KWPN_RC_HOMING_MISSILE:
		m_pOwner->m_pUser->ActivateTutorial(TUTORIAL_BLOCKING, kTutorialTime, 1);
		break;
	default:
		break;
	}
}

void WarningIndicatorService::UpdateScreenPos(float dt, HUD::WarningIndicatorParams& params, SeInstanceCameraNode* camera, const SlSimdMath::SlVector4& position, Racer*, float centreX, float centreY)
{
	const int inFront = RacerMarkers::RacerMarkerService::CalculateScreenPositions(dt, params, camera, position, m_pOwner);
	params.m_onScreen = fabsf(params.m_x) < 1.0f && fabsf(params.m_y) < 1.0f;
	float aspect = 1.0f;
	const SePtr<SeInstanceNode> viewport = RaceHandler::m_pWorld->m_pCameraManager->GetViewportForRacer(m_pOwner);
	if (viewport.Get() != 0)
	{
		aspect = SeWindowManager_GetDefaultAspect();
	}

	float screenX = params.m_x * 0.5f + 0.5f;
	screenX = screenX < 0.0f ? 0.0f : (screenX > 1.0f ? 1.0f : screenX);
	float screenY = params.m_y * 0.5f + 0.5f;
	screenY = screenY < 0.0f ? 0.0f : (screenY > 1.0f ? 1.0f : screenY);
	const float offsetX = aspect * screenX - centreX * aspect;
	const float offsetY = screenY - centreY;
	const float length = sqrtf(offsetX * offsetX + offsetY * offsetY);
	float directionX = 0.0f;
	float directionY = 0.0f;
	if (length > 0.0f)
	{
		directionX = offsetX / length;
		directionY = offsetY / length;
	}
	const float cosine = directionX < -1.0f ? -1.0f : (directionX > 1.0f ? 1.0f : directionX);
	const float angle = acosf(cosine);
	params.m_rotation = (directionY >= 0.0f ? 1.0f : -1.0f) * angle + kHalfPi;

	const SlSimdMath::SlVec toOwner = SlSimdMath::SlVec(static_cast<SeInstanceTransformNode*>(m_pOwner->GetNode().Get())->m_local.row[3]) - SlSimdMath::SlVec(position);
	const float distance = SlSimdMath::Sqrt(SlSimdMath::LengthSq3(toOwner)).X();
	params.m_depth = inFront != 0 ? distance : -distance;

	const WarningIndicatorSetup* const setup = m_pSetup;
	float blend = setup->m_mFMarkerScaleDistMax <= 0.0f ? 1.0f : distance / setup->m_mFMarkerScaleDistMax;
	blend = blend < 0.0f ? 0.0f : (blend > 1.0f ? 1.0f : blend);
	float stepped = 1.0f - powf(1.0f - blend, setup->m_mFMarkerScalePower);
	if (setup->m_mUNumScaleSteps != 0)
	{
		const float stepSize = 1.0f / static_cast<float>(setup->m_mUNumScaleSteps);
		stepped = stepSize * (static_cast<float>(floor(stepped / stepSize)) + 1.0f);
		stepped = stepped < 0.0f ? 0.0f : (stepped > 1.0f ? 1.0f : stepped);
	}
	const float scale = (stepped * m_pSetup->m_mFMarkerScaleMin + m_pSetup->m_mFMarkerScaleMax * (1.0f - stepped)) * m_pSetup->m_mFMarkerGlobalScale;
	params.m_scale = scale;
	params.m_iconScale = m_pSetup->m_mFMarkerIconScale;
	params.m_droplet = scale <= m_pSetup->m_mFDropletScaleSize;
	params.m_targetAlpha = distance <= m_pSetup->m_mFMaxDistance ? 1.0f : 0.0f;
	params.m_flashPeriod = distance < m_pSetup->m_mFGameModeFlashDistance ? m_pSetup->m_mFFlashSpeed : 0.0f;
	RacerMarkers::RacerMarkerService::SmoothAndClampPositions(dt, params);
}

// (not in the original: in the draw group the markers are placed at each display frame instead: RacerMarkers_FrameUpdate)
void WarningIndicatorService::UpdateService(float dt)
{
	if (SeTickRate::g_hudPerFrame == 0)
	{
		PlaceMarkers(dt);
	}
}

void WarningIndicatorService::PlaceMarkers(float dt)
{
	using namespace SlSimdMath;
	m_incomingLockOn = 0;
	if (m_pOwner == 0 || m_hasSetup == 0 || m_pOwner->m_view == Racer::kNoView)
	{
		return;
	}
	const SePtr<SeWindowNode> viewport(RaceHandler::m_pWorld->m_pCameraManager->GetViewportForRacer(m_pOwner).Get());
	if (viewport.Get() == 0)
	{
		return;
	}
	const SePtr<SeInstanceCameraNode> camera = viewport->m_pCamera;
	const SlVec centre = SlVec(*m_pOwner->GetTrackUp()) * SplatX(SlVec(SimdFloat(0.5f)))
		+ SlVec(RacerMarkers_DrawnPosition(m_pOwner, static_cast<SeInstanceTransformNode*>(m_pOwner->GetNode().Get())->m_local.row[3]));
	const SlMatrix4& viewProjection = camera->m_View_Projection;
	SlVector4 clip;
	(SplatY(centre) * SlVec(viewProjection.row[1]) + SplatX(centre) * SlVec(viewProjection.row[0])
		+ (SplatZ(centre) * SlVec(viewProjection.row[2]) + SlVec(viewProjection.row[3]))).Store(clip);
	const float signX = clip.W() < 0.0f ? -1.0f : 1.0f;
	const float x = clip.X() * signX;
	const float signY = !(clip.W() < 0.0f) ? 1.0f : -1.0f;
	const float screenX = x / clip.W();
	const float centreX = screenX * 0.5f + 0.5f;
	const float y = -clip.Y() * signY;
	const float screenY = y / clip.W();
	const float centreY = screenY * 0.5f + 0.5f;

	RaceHandler::m_pWorld->m_pWeaponManager->GetClosestWeaponsTargetedAtPlayer(m_pOwner, m_incoming, 8, m_numIncoming);
	for (int i = 0; i < 8; ++i)
	{
		m_markers[i].m_targetFade = 0.0f;
		m_markers[i].m_targetAlpha = 0.0f;
	}
	HUD::WarningIndicatorParams* closestMarker = 0;
	int blocking = 0;
	WeaponObject* closestWeapon = 0;
	unsigned int shinobi = 0;
	m_blockWeapon = 0;
	float closest = kNoMarker;
	for (unsigned int i = 0; i < m_numIncoming; ++i)
	{
		WeaponObject* const weapon = m_incoming[i];
		if (weapon == 0)
		{
			continue;
		}
		blocking = blocking != 0
			|| (WeaponObject::IsTypeRocket(weapon->m_type) != 0 && weapon->m_pRocket->CanBeCancelled())
			|| (weapon->m_type == KWPN_RC_HOMING_MISSILE && weapon->m_pRCVehicle->IsChasing() != 0) ? 1 : 0;
		HUD::WarningIndicatorParams* const marker = GetFreeMarker(m_incoming[i], 0);
		if (marker == 0)
		{
			continue;
		}
		const SlVec height = SlVec::Splat(m_pSetup->m_mFHeightOffset);
		// (not in the original: at a display frame, where the frame draws the weapon)
		const SlVec weaponPosition(SeTickRate::g_inFrameUpdate != 0 ?
			SeInstanceEntityNode::DrawnPoint(m_incoming[i]->m_sceneNodes[0].Get(), m_incoming[i]->m_position) : m_incoming[i]->m_position);
		SlVector4 position;
		(height * SlVec(*m_pOwner->GetTrackUp()) + weaponPosition).Store(position);
		UpdateScreenPos(dt, *marker, viewport->m_pCamera.Get(), position, m_pOwner, centreX, centreY);
		const float flash = m_incoming[i]->GetIsInBlockingDistance() != 0 ? m_pSetup->m_mFFlashSpeed : 0.0f;
		marker->m_flashPeriod = flash;
		marker->m_icon = g_WarningIndicator_IconHashes[g_WarningIndicator_IconIndex[m_incoming[i]->m_type]];
		marker->m_pWeapon = m_incoming[i];
		if ((static_cast<double>(closest) == static_cast<double>(kNoMarker) || fabsf(marker->m_depth) < closest) && marker->m_targetAlpha > 0.0f)
		{
			closestWeapon = m_incoming[i];
			m_blockWeapon = closestWeapon;
			closest = fabsf(marker->m_depth);
			closestMarker = marker;
		}
	}

	for (unsigned int i = 0; i < 10; ++i)
	{
		const unsigned int mode = m_shinobiModes[i];
		if (mode == 0 || RaceHandler::m_ppCar == 0 || static_cast<int>(i) < 0 || static_cast<int>(i) >= RaceHandler::m_iNumCarsInRace)
		{
			continue;
		}
		Racer* const racer = RaceHandler::m_ppCar[i];
		if (racer == 0)
		{
			continue;
		}
		unsigned int icon = kShinobiIcon;
		if (mode == 1)
		{
			icon = kShinobiIcon_Mode1;
		}
		HUD::WarningIndicatorParams* const marker = GetFreeMarker(0, racer);
		if (marker == 0)
		{
			continue;
		}
		const SlVec height = SlVec::Splat(m_pSetup->m_mFHeightOffset);
		SlVector4 position;
		(height * SlVec(*m_pOwner->GetTrackUp()) + SlVec(m_shinobiPositions[i])).Store(position);
		UpdateScreenPos(dt, *marker, viewport->m_pCamera.Get(), position, m_pOwner, centreX, centreY);
		marker->m_icon = icon;
		if ((shinobi == 0 || fabsf(marker->m_depth) < closest) && marker->m_targetAlpha > 0.0f)
		{
			closestMarker = marker;
			shinobi = 1;
			closestWeapon = 0;
			m_blockWeapon = 0;
			closest = fabsf(marker->m_depth);
		}
	}

	HUD::ScreenMarkerBase* sorted[kNumMarkers];
	for (int i = 0; i < 8; ++i)
	{
		sorted[i] = &m_markers[i];
	}
	std::sort(sorted, sorted + 8, MarkerDepthComparer);
	RacerMarkers::RacerMarkerService::UpdateOpacities(dt, sorted, 8, 4.0f, 4.0f);
	int firstInFront = 8;
	for (int i = 0; i < 8; ++i)
	{
		if (sorted[i]->m_depth >= 0.0f)
		{
			if (firstInFront == 8)
			{
				firstInFront = i;
			}
			sorted[i]->m_sortIndex = static_cast<float>(i) + 1.0f;
		}
		if (sorted[i]->m_alpha > 0.0f)
		{
			m_incomingLockOn = 1;
		}
	}
	for (int i = firstInFront - 1; i >= 0; --i)
	{
		sorted[i]->m_sortIndex = static_cast<float>(firstInFront - i);
	}

	if (blocking != 0)
	{
		UpdateBlockingTutorial();
	}
	if ((closestWeapon != 0 && m_soundWeapon != closestWeapon) || (shinobi != 0 && m_soundShinobi != shinobi))
	{
		Racer* const listener = m_pOwner;
		if (listener != 0 && listener->m_control != EControlType_AI &&
			listener->m_control != EControlType_RemoteAI && listener->m_control != EControlType_Remote)
		{
			const unsigned int mask = RaceHandler::m_pWorld->m_pAudioManager->GetCtrlrMaskFromRacer(listener, 7);
			RaceHandler::m_pWorld->m_pAudioManager->Play2DSound(m_incomingSound, 0, mask);
		}
	}

	int closestIndex = -1;
	for (unsigned int i = 0; i < 8; ++i)
	{
		if (&m_markers[i] == closestMarker)
		{
			closestIndex = i;
			break;
		}
	}
	float arrow = kPi;
	if (closestMarker != 0)
	{
		arrow = static_cast<float>(closestMarker->m_rotation + static_cast<double>(kPi));
	}
	HUD::MsgParam message[7];
	message[0].m_pMarkers = m_markers;
	message[1].m_int = 8;
	message[2].m_int = closestIndex;
	message[3].m_float = centreX;
	message[4].m_float = centreY;
	message[5].m_float = arrow;
	message[6].m_pRacer = m_pOwner;
	RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_WARNING_SET_MARKER, m_pOwner->m_view, message, 7);
	m_soundShinobi = shinobi;
	m_soundWeapon = closestWeapon;
}

void WarningIndicatorService::OnMsg(Message*)
{
}

// 0x00609E60 folded on PC with AllStar::RacerAllStarPower::SetServiceObject
void WarningIndicatorService::SetServiceObject(void* object)
{
	m_pOwner = static_cast<Racer*>(object);
}
