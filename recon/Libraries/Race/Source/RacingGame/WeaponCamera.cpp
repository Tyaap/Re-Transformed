#include "WeaponObject.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffScreenFit.h"
#include "SlSceneManager/Common/SlSceneEntity.h"
#include "WeaponObject_Mine.h"
#include "WeaponObject_RCHomingMissile.h"
#include "WeaponObject_Rocket.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "SeCore/Common/SeRTTI.h"
#include "WeaponCamera.h"
#include "SlCore/Common/SlColourStatic.h"
#include "SlMaths/Common/SlVector4.h"
#include "GameAudioManager.h"
#include "Libraries/Race/Source/World.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SeRender/Common/SeWindow.h"
#include "SeCore/Common/SePtr.h"
#include "SlMaths/Common/SlSimd.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SlPhysics/Common/Camera/SlCameraPerlinNoise.h"
#include "SeRender/Common/SeCamera.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeCore/Common/SeTickRate.h"
#include "Libraries/Water/Common/WaterSceneTaskHD.h"
#include "Libraries/Race/Source/JumboMapHUD.h"
#include "SeRender/Common/SePrimManager.h"
#include "SeRender/Common/SeMaterial.h"
#include "SlRender/Common/SlRenderState.h"
#include "SlRuntimePrim/Common/SlRuntimePrimStreams.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/SecondaryScreenManager.h"
#include "SeCore/Common/SeNodeRelease.h"
#include "RaceHandler.h"
#include "SeSceneGraph/Common/SeScene.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeRender/Common/SeTextureManager.h"
#include "SlRender/Common/SlTexture.h"
#include "SeRender/Common/SeTexture.h"
#include "SeRender/Common/SeWindowNodeCreationParams.h"
#include "SlCore/Common/SlColourf.h"
#include "SlMemory/Common/SlMemory.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "SeCore/Common/SeCreateNode.h"
#include "Libraries/Race/Source/WeaponEffect_IceCannon.h"
#include "Libraries/Race/Source/WeaponManager.h"
#include "Track.h"
#include "CameraManager.h"
#include "Libraries/Race/Source/StateMachine.h"
#include "Libraries/Race/Source/BehaviourRespot.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeCore/Common/SeNodeBase.h"
#include "Libraries/Race/Source/GenHashTable_ServiceHashes.h"
#include "SlMaths/Common/SlMatrix4Helpers.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <math.h>

class SeMenu;

namespace
{
	// Guessed: the names.
	enum
	{
		kWeaponEvent_StartOnSecondScreen = 16,
		kWeaponEvent_StopOnSecondScreen = 17,
		kWeaponEvent_CollisionOnSecondScreen = 18
	};

	const float kFollowRacerTime = 5.0f;
	const float kWeaponMatrixRate = 6.3216f;  // a second (the original kept 0.9 an update)
	const double kRacerEaseRate = 0.75;
}

SePtr<SeWindowNode> WeaponCamera::ms_pDRCWindow;  // 0x00BC79B4

WeaponCamera* g_WeaponCamera_Instance;  // 0x00BC7968  set by OnCreate
char g_WeaponCamera_Initialised;  // 0x00BC796C

// the camera offsets (back, back noise, up, up noise, look ahead) of the weapon kinds: 0 the RC
// vehicles and rockets, 2 the mines; 1 is a racer's
WeaponCamera::CameraOffset g_WeaponCamera_Offsets[3] = { { 2.75f, 1.25f, 1.25f, 0.75f, 4.0f },{ 3.75f, 1.25f, 1.5f, 0.75f, 4.0f },{ 5.75f, 1.25f, 2.25f, 1.0f, 8.0f } }; // 0x00B650CC

static const SlSimdMath::SlMatrix4& BlendMatrices(const SlSimdMath::SlMatrix4& a, const SlSimdMath::SlMatrix4& b, SlSimdMath::SlMatrix4& out, float t)  // 0x00685460
{
	using namespace SlSimdMath;
	const SlVec bt = SlVec::Splat(t);
	const SlVec as = SlVec::Splat(1.0f - t);
	(SlVec(b.row[1]) * bt + SlVec(a.row[1]) * as).Store(out.row[1]);
	(SlVec(b.row[2]) * bt + SlVec(a.row[2]) * as).Store(out.row[2]);
	Cross3(SlVec(out.row[1]), SlVec(out.row[2])).Store(out.row[0]);
	Cross3(SlVec(out.row[2]), SlVec(out.row[0])).Store(out.row[1]);
	(SlVec(b.row[3]) * bt + SlVec(a.row[3]) * as).Store(out.row[3]);
	return out;
}

WeaponCamera::CameraOffset WeaponCamera::CameraOffset::BlendOffsets(const CameraOffset& a, const CameraOffset& b, float t)
{
	const float s = 1.0f - t;
	CameraOffset out;
	out.m_back = a.m_back * t + s * b.m_back;
	out.m_backNoise = a.m_backNoise * t + b.m_backNoise * s;
	out.m_up = a.m_up * t + b.m_up * s;
	out.m_upNoise = a.m_upNoise * t + b.m_upNoise * s;
	out.m_lookAhead = s * b.m_lookAhead + a.m_lookAhead * t;
	return out;
}

void WeaponCamera::TrackRacer(Racer* racer)
{
	if (racer != 0)
	{
		m_blend = 1.0f;
		m_followingRacer = true;
		m_following = true;
		m_trackingRacer = 1;
		m_pRacer = racer;
		m_pObject = 0;
		SlSimdMath::SlMat::Identity().Store(m_matrix);
		m_distance = 5.0f;
		m_lastPosition = racer->GetPhysPosition();
	}
	else
	{
		m_followingRacer = false;
		m_following = false;
	}
}

int WeaponCamera::GetRealWeaponType(const WeaponObject* weapon)
{
	switch (weapon->m_type)
	{
	case kWPN_1ST_PLACE_ATTACK_PROJECTILE:
		return kCameraKind_FirstPlace;
	case kWPN_NON_HOMING_ROCKET:
	case kWPN_NON_HOMING_ROCKET_ALT:
	case kWPN_WATER_ICE_CANNON:
	case kWPN_WATER_ICE_CANNON_ALT:
	case kWPN_AIR_ICE_CANNON:
	case kWPN_AIR_ICE_CANNON_ALT:
		return kCameraKind_Rocket;
	case kWPN_FLIPPY:
		return kCameraKind_Flippy;
	case kWPN_BOOST:
		return kCameraKind_Boost;
	case kWPN_SHIELD:
	case kWPN_SUPER_GLOVE:
		return kCameraKind_Shield;
	case kWPN_MINE:
		return kCameraKind_Mine;
	case kWPN_FIREWORK:
		return kCameraKind_Firework;
	case kWPN_BLAST:
		return kCameraKind_Blast;
	case kWPN_WARP:
		return kCameraKind_Warp;
	case KWPN_RC_HOMING_MISSILE:
		return kCameraKind_RCMissile;
	default:
		return kCameraKind_None;
	}
}

SlSimdMath::SlMatrix4 WeaponCamera::GetWeaponTrackMatrix(WeaponObject* weapon)
{
	switch (GetRealWeaponType(weapon))
	{
	case kCameraKind_RCMissile:
		return weapon->m_pRCVehicle->m_matrix;
	case kCameraKind_Mine:
	case kCameraKind_Firework:
		return weapon->m_pMine->GetTransform();
	case kCameraKind_FirstPlace:
	case kCameraKind_Flippy:
		return weapon->m_pRocket->m_matrix;
	default:
	{
		SlSimdMath::SlMatrix4 identity;
		SlSimdMath::SlMat::Identity().Store(identity);
		return identity;
	}
	}
}

void WeaponCamera::EnsureWindowIsEnabled()
{
	if (m_windowShown)
	{
		return;
	}
	m_windowShown = true;
	ms_pDRCWindow->SetWindowFlag(SeWindowNode::WindowFlag_Hidden, false);
	JumboMapHUD* const hud = m_pJumboMapHUD.Get();
	if (hud != 0)
	{
		hud->CameraWindowOn();
	}
}

int WeaponCamera::OnCreatedObjectFromFile()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoUpdateCallback);
	return 1;
}

void WeaponCamera::WeaponDestroyed(WeaponObject* weapon)
{
	if (weapon != m_pObject)
	{
		return;
	}
	if (weapon->m_numHitRacers == 0)
	{
		m_following = false;
		m_pObject = 0;
	}
	else
	{
		if (GetRealWeaponType(weapon) == kCameraKind_Rocket)
		{
			const WeaponEffect_IceCannon* const ice = static_cast<const WeaponEffect_IceCannon*>(
				m_pObject->m_pHitRacers[0]->m_services.GetService(ServiceHash_EFFECT_ICECANNON));
			if (ice == 0 || ice->m_frozen != WeaponEffect_IceCannon::kStrength_Third)
			{
				m_following = false;
				m_pObject = 0;
				return;
			}
		}
		if (GetRealWeaponType(weapon) == kCameraKind_Blast)
		{
			m_hitTimer = 5.0f;
			m_hitRacerCount = weapon->m_numHitRacers;
			for (int i = 0; i < weapon->m_numHitRacers; ++i)
			{
				m_hitRacers[i] = weapon->m_pHitRacers[i];
			}
			m_following = false;
			return;
		}
		m_trackingRacer = 1;
		m_pRacer = m_pObject->m_pHitRacers[0];
		switch (GetRealWeaponType(weapon))
		{
		case kCameraKind_RCMissile:
		case kCameraKind_FirstPlace:
		case kCameraKind_Flippy:
			m_blend = 0.0f;
			m_matrix = m_lastWeaponMatrix;
			break;
		default:
			m_blend = 1.0f;
			SlSimdMath::SlVec(SlSimdMath::cXAxis).Store(m_matrix.row[0]);
			SlSimdMath::SlVec(SlSimdMath::cYAxis).Store(m_matrix.row[1]);
			SlSimdMath::SlVec(SlSimdMath::cZAxis).Store(m_matrix.row[2]);
			SlSimdMath::SlVec(SlSimdMath::cWAxis).Store(m_matrix.row[3]);
			break;
		}
		m_distance = 5.0f;
		m_pObject = 0;
		const WeaponAudioInfo* const audio = GameDatabase::GetWeaponAudio(m_weaponSoundType);
		if (audio != 0)
		{
			GameAudioManager* const manager = RaceHandler::m_pWorld->m_pAudioManager;
			const unsigned int output = manager->GetAudioOutputRoutingIndexFromControllerTypeAndSoundCat(
				static_cast<EControlTypes>(weapon->m_pOwnerRacer->m_control), 3);
			RaceHandler::m_pWorld->m_pAudioManager->Play2DSound(SlStringT<char>(audio->m_events[kWeaponEvent_CollisionOnSecondScreen]), 0, output);
			SlDebugPrintfNoLevel("**AUDIO** Playing DRC Weapon Collision (%s)\n", audio->m_events[kWeaponEvent_CollisionOnSecondScreen]);
		}
	}
	if (m_weaponSoundPlaying)
	{
		const WeaponAudioInfo* const stopped = GameDatabase::GetWeaponAudio(m_weaponSoundType);
		if (stopped != 0)
		{
			RaceHandler::m_pWorld->m_pAudioManager->Play2DSound(SlStringT<char>(stopped->m_events[kWeaponEvent_StopOnSecondScreen]), 0, 0);
			SlDebugPrintfNoLevel("**AUDIO** Stopping DRC Weapon (%s)\n", stopped->m_events[kWeaponEvent_StopOnSecondScreen]);
		}
		m_weaponSoundPlaying = false;
		m_weaponSoundType = -1;
	}
}

void WeaponCamera::EnsureWindowIsDisabled()
{
	const unsigned int actAsPrimary = SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->m_actAsPrimary;
	if (!m_windowShown)
	{
		return;
	}
	if (m_pJumboMapHUD.Get() != 0 && m_pJumboMapHUD->CameraWindowIsOn())
	{
		m_pJumboMapHUD->CameraWindowOff();
	}
	if (!m_windowShown)
	{
		return;
	}
	if (actAsPrimary == 0 && m_pJumboMapHUD.Get() != 0 && !m_pJumboMapHUD->CameraWindowIsOff())
	{
		return;
	}
	m_windowShown = false;
	m_followingRacer = false;
	ms_pDRCWindow->SetWindowFlag(SeWindowNode::WindowFlag_Hidden, true);
	if (m_weaponSoundPlaying)
	{
		const WeaponAudioInfo* const audio = GameDatabase::GetWeaponAudio(m_weaponSoundType);
		if (audio != 0)
		{
			RaceHandler::m_pWorld->m_pAudioManager->Play2DSound(SlStringT<char>(audio->m_events[kWeaponEvent_StopOnSecondScreen]), 0, 0);
			SlDebugPrintfNoLevel("**AUDIO** Stopping DRC Weapon (%s)\n", audio->m_events[kWeaponEvent_StopOnSecondScreen]);
		}
		m_weaponSoundPlaying = false;
		m_weaponSoundType = -1;
	}
}

// A launched weapon is followed on the second screen when that screen is the player's own (not acting as the primary,
// no clone player), the weapon is a real projectile type of a gamepad racer and nothing is followed yet: any weapon
// sound still playing stops and the new weapon's starts on its owner's output.
void WeaponCamera::WeaponLaunched(WeaponObject* weapon)
{
	if (SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->m_actAsPrimary != 0 || g_GameConfig.m_secondaryScreenUser >= 0 ||
		weapon->m_type >= kWPN_MAX_TYPES)
	{
		return;
	}
	Racer* const owner = weapon->m_pOwnerRacer;
	const int control = owner->m_control;
	if (control == EControlType_AI || control == EControlType_RemoteAI || control == EControlType_Remote ||
		!owner->IsDRCPlayer() || m_followingRacer)
	{
		return;
	}
	m_hitRacerCount = 0;
	if (GetRealWeaponType(weapon) == kCameraKind_Boost)
	{
		return;
	}
	m_pObject = weapon;
	m_following = true;
	m_trackingRacer = 0;
	m_resetWeaponMatrix = 1;
	m_lastPosition = weapon->m_position;
	if (m_weaponSoundPlaying)
	{
		const WeaponAudioInfo* const stopped = GameDatabase::GetWeaponAudio(m_weaponSoundType);
		if (stopped != 0)
		{
			RaceHandler::m_pWorld->m_pAudioManager->Play2DSound(SlStringT<char>(stopped->m_events[kWeaponEvent_StopOnSecondScreen]), 0, 0);
			SlDebugPrintfNoLevel("**AUDIO** Stopping DRC Weapon (%s)\n", stopped->m_events[kWeaponEvent_StopOnSecondScreen]);
		}
		m_weaponSoundPlaying = false;
		m_weaponSoundType = -1;
	}
	m_weaponSoundPlaying = true;
	const int type = weapon->m_type;
	m_weaponSoundType = type;
	const WeaponAudioInfo* const audio = GameDatabase::GetWeaponAudio(type);
	if (audio == 0)
	{
		return;
	}
	GameAudioManager* const manager = RaceHandler::m_pWorld->m_pAudioManager;
	const unsigned int output = manager->GetAudioOutputRoutingIndexFromControllerTypeAndSoundCat(
		static_cast<EControlTypes>(weapon->m_pOwnerRacer->m_control), 3);
	manager->Play2DSound(SlStringT<char>(audio->m_events[kWeaponEvent_StartOnSecondScreen]), 0, output);
	SlDebugPrintfNoLevel("**AUDIO** Starting DRC Weapon (%s)\n", audio->m_events[kWeaponEvent_StartOnSecondScreen]);
}

SePtr<SeDefinitionMaterialNode> WeaponCamera::GetMaterial() const
{
	return m_material;
}

// The camera's picture as the tool's quad, in white, with the render state the quad needs (only
// the bits of the mask are the callback's).
bool WeaponCamSTCB::RenderObject(unsigned int, const CCallbackObject*, const PosData* vertices)
{
	const SePtr<SeDefinitionMaterialNode> material(m_pCamera->GetMaterial().Get());
	if (material.Get() == 0)
	{
		return true;
	}
	SlRenderState state;
	state.m_bits.m_blendEnable = 0;
	state.m_bits2.m_blendEnable = 0;
	state.m_bits.m_alphaTestEnable = 0;
	state.m_bits2.m_alphaTestEnable = 0;
	state.m_masks[0] = SlRenderStateMask0_BlendEnable | SlRenderStateMask0_AlphaTestEnable;
	SlPrimPacket_PosColTex packet;
	material->SetBasicState(state);
	if (SePrimManager::ms_pSE_RTTI_SINGLETON->GetPosColTexBuffer(material.Get(), SlPrimitiveType_TriangleList, 6, 4, packet, 1, 0, 0) == 0)
	{
		return true;
	}
	const SiffScreenFit::Fit fit = SiffScreenFit::ForDrawnWindow();  // not in the original
	for (unsigned int i = 0; i < 4; ++i)
	{
		const PosData& from = vertices[i];
		SlPrimVertex_PosColTex& to = packet.m_pVertices[i];
		to.m_position[0] = SiffScreenFit::ToScreen(from.m_x, fit.m_x) * 1000.0f;
		to.m_position[1] = SiffScreenFit::ToScreen(from.m_y, fit.m_y) * 1000.0f;
		to.m_position[2] = 0.0f;
		to.m_colour = SlColourStatic<SlColourRGBA>::WHITE.m_packed;
		to.m_texCoord[0] = from.m_u;
		to.m_texCoord[1] = from.m_v;
	}
	const unsigned int base = packet.m_baseVertex;
	packet.m_pIndices[0] = base;
	packet.m_pIndices[1] = base + 1;
	packet.m_pIndices[2] = base + 2;
	packet.m_pIndices[3] = base;
	packet.m_pIndices[4] = base + 2;
	packet.m_pIndices[5] = base + 3;
	return true;
}

// the weapon manager's destroy hook: only when the camera exists
void WeaponCamera::NotifyWeaponDestroyed(WeaponObject* weapon)
{
	if (g_WeaponCamera_Instance != 0)
	{
		g_WeaponCamera_Instance->WeaponDestroyed(weapon);
	}
}

// The weapon manager's launch hook: only when the camera exists.
void WeaponCamera::NotifyWeaponLaunched(WeaponObject* weapon)
{
	if (g_WeaponCamera_Instance != 0)
	{
		g_WeaponCamera_Instance->WeaponLaunched(weapon);
	}
}

WeaponCamera::WeaponCamera()
{
	m_unknown84 = 0;
	m_clock = 0.0f;
	m_trackingRacer = 0;
	m_following = false;
	m_pRacer = 0;
	m_pObject = 0;
	m_resetWeaponMatrix = 1;
	m_hitRacerCount = 0;
	m_pJumboMapHUD = static_cast<JumboMapHUD*>(0);
	m_pCallback = 0;
	m_callbacksInstalled = 0;
	m_followingRacer = false;
}

SE_RTTI* WeaponCamera::GetSE_RTTI() const
{
	return &WeaponCamera::m_SE_RTTI;
}

SE_RTTI* WeaponCamera::GetSE_RTTIPtr() const
{
	return &WeaponCamera::m_SE_RTTI;
}

int WeaponCamera::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int WeaponCamera::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void WeaponCamera::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeManagerBase* WeaponCamera::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

void WeaponCamera::SetJumboMapHUD(SePtr<JumboMapHUD> hud)
{
	m_pJumboMapHUD = hud;
}

WeaponCamera::~WeaponCamera()
{
	if (m_pCallback != 0)
	{
		delete m_pCallback;
		m_pCallback = 0;
	}
}

void WeaponCamera::Disable()
{
	SeWindowNode* const window = ms_pDRCWindow.Get();
	if (window == 0)
	{
		return;
	}
	window->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
	SeWindowManager::RemoveActiveWindow(ms_pDRCWindow);
}

void WeaponCamera::TrackObject(const SlSimdMath::SlMatrix4& matrix, const CameraOffset& offset)
{
	using namespace SlSimdMath;
	// the move an update of the original's (60 a second), squared: the speed at any tick
	const float kMaxMoved = 12.0f;
	const float updates = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime * 60.0f;
	float moved = LengthSq3(SlVec(matrix.row[3]) - SlVec(m_lastPosition)).X();
	moved = updates > 0.0f ? moved / (updates * updates) : 0.0f;
	if (moved < 0.0f)
	{
		moved = 0.0f;
	}
	else if (moved > kMaxMoved)
	{
		moved = kMaxMoved;
	}
	moved = moved / kMaxMoved;
	const float side = SlCameraPerlinNoise::GetPerlinNoise(m_clock + 100.0f, 0.5f, 6) * moved;
	const float lift = SlCameraPerlinNoise::GetPerlinNoise(m_clock + 50.0f, 0.5f, 6) * moved;
	const float back = SlCameraPerlinNoise::GetPerlinNoise(m_clock, 0.5f, 6) * moved;
	m_clock = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime * 0.75f + m_clock;
	const float along = -(offset.m_backNoise * back + offset.m_back);
	const float across = side * 1.5f;
	const float up = offset.m_upNoise * lift + offset.m_up;
	SlVector4 position = ((SlVec::Splat(along) * SlVec(matrix.row[2]) + SlVec::Splat(across) * SlVec(matrix.row[0])) + SlVec::Splat(up) * SlVec(matrix.row[1])) +
		SlVec(matrix.row[3]);
	position.W() = 1.0f;
	m_lastPosition = matrix.row[3];
	const SlVector4 look = Normalise3((SlVec::Splat(offset.m_lookAhead) * SlVec(matrix.row[2]) + SlVec(matrix.row[3])) - SlVec(position));
	SlMatrix4A camera;
	SlMatrix4_FromDirection(&camera.AsMatrix4(), look, matrix.row[1], position);
	SeInstanceCameraNode* const node = m_camera.Get();
	CopyMatrix(node->m_local, camera.AsMatrix4());
	node->m_bLocalChanged = 1;
	node->SignalDirty();
	if (SeNodeBase::ms_SystemIsInEditMode != 0)
	{
		CopyMatrix(m_camera.Get()->m_initialMatrix, m_camera.Get()->m_local);
	}
}

// the first weapon camera joins the scene root and makes the
// shared grey "WeaponWindow" window (0x8 render mask, a 320x180 render texture, mirrored with the
// tracks) for the window manager and the water task, with its own camera (fov 70, aspect 1, near
// 0.5, far 50000, flag 0x20000), the material on the texture and its render callback; no weapon
// sound plays and the window starts hidden. Later ones only do the base node's OnCreate.
int WeaponCamera::OnCreate()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoUpdateCallback);
	if (g_WeaponCamera_Initialised != 0)
	{
		return SeInstanceNode::OnCreate();
	}
	g_WeaponCamera_Initialised = 1;
	const SePtr<SeGraphNode> root(SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode());
	root->AddChildTail(SePtr<SeGraphNode>(this));

	SeWindowNodeCreationParams window;
	window.m_backgroundColour = SlColourfRGBA(0.3f, 0.3f, 0.3f, 1.0f);
	window.m_pName = "WeaponWindow";
	window.m_platform0C = 1;
	window.m_enableRenderDebug = 0;
	window.m_renderMask = SlSceneLayer_View0 << 3;
	window.m_extraRenderMask = SlSceneLayer_Light0 << 3;
	window.m_unknown5C = 0;
	window.m_addRootScene = 1;
	window.m_useToneMapping = 1;
	window.m_hasShadowQuality = 1;
	window.m_shadowSize = 64;
	window.m_shadowQuality = 0;
	window.m_shadowsEnabled = 0;
	window.m_noMotionBlur = 1;
	window.m_noSsao = 1;
	ms_pDRCWindow = SeWindowNode::Create(window);
	SeWindowManager::AddActiveWindow(ms_pDRCWindow);
	WaterSceneTask::AddWindow(ms_pDRCWindow);
	m_windowShown = true;

	m_camera = SeCreateNode<SeInstanceCameraNode>();
	m_camera->m_fov = 70.0f;
	m_camera->SetAspect(1.0f);
	m_camera->m_nearPlane = 0.5f;
	m_camera->m_farPlane = 50000.0f;
	m_camera->m_cameraFlags.m_perspective = 1;
	SeInstanceCameraNode* const camera = m_camera.Get();
	camera->ModifyNodeBaseFlags(SeNodeBaseFlag_DontSave, 0);
	ms_pDRCWindow->m_pCamera = SePtr<SeInstanceCameraNode>(m_camera.Get());
	SeWindowNode* const node = ms_pDRCWindow.Get();
	node->SetWindowFlag(SeWindowNode::WindowFlag_Flip3DWinding, g_GameConfig.m_mirrored != 0);

	SlTextureCreationParams texture;
	texture.m_format = 1;
	texture.m_compressed = 1;
	texture.m_width = 320;
	texture.m_height = 180;
	texture.m_depth = 1;
	texture.m_arraySize = 1;
	texture.m_cubeMap = 0;
	texture.m_renderTarget = 1;
	m_texture = SeTextureManager::ms_pSE_RTTI_SINGLETON->CreateRuntimeTexture(texture);
	ms_pDRCWindow->SetRenderTarget(0, m_texture);
	m_material = SeMaterialManager::ms_pSE_RTTI_SINGLETON
		->CreateRuntimeMaterial(&m_texture, sizeof(m_texture));
	m_weaponSoundPlaying = false;
	m_weaponSoundType = -1;
	g_WeaponCamera_Instance = this;
	WeaponCamSTCB* const callback = new WeaponCamSTCB;
	callback->m_pCamera = this;
	m_pCallback = callback;
	EnsureWindowIsDisabled();
	return SeInstanceNode::OnCreate();
}

int WeaponCamera::OnScheduledForDeletion()
{
	if (ms_pDRCWindow != 0)
	{
		WaterSceneTask::RemoveWindow(ms_pDRCWindow);
		SeWindowManager::RemoveActiveWindow(ms_pDRCWindow);
		ms_pDRCWindow->m_pCamera = SePtr<SeInstanceCameraNode>();
		ms_pDRCWindow = 0;
	}
	if (m_camera != 0)
	{
		m_camera = static_cast<SeInstanceCameraNode*>(0);
	}
	if (g_WeaponCamera_Instance != 0)
	{
		g_WeaponCamera_Instance = 0;
		g_WeaponCamera_Initialised = 0;
	}
	m_pJumboMapHUD = static_cast<JumboMapHUD*>(0);
	return 1;
}

void WeaponCamera::OnUpdate()
{
	const bool windowTaken = SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->m_actAsPrimary != 0 ||
		(m_pJumboMapHUD.Get() != 0 && !m_pJumboMapHUD->RearViewWindowIsOff());
	if (!m_callbacksInstalled)
	{
		RaceHandler::m_pWorld->m_pWeaponManager->m_pDestroyCallback = &WeaponCamera::NotifyWeaponDestroyed;
		RaceHandler::m_pWorld->m_pWeaponManager->m_pLaunchCallback = &WeaponCamera::NotifyWeaponLaunched;
		m_callbacksInstalled = 1;
	}
	if (windowTaken)
	{
		m_following = false;
		EnsureWindowIsDisabled();
		return;
	}

	if (!m_following && m_hitRacerCount != 0)
	{
		const float timer = m_hitTimer - SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
		m_hitTimer = timer;
		if (timer > 0.0f)
		{
			for (int i = 0; i < m_hitRacerCount; ++i)
			{
				if (!m_hitRacers[i]->IsInTeleportState(0))
				{
					continue;
				}
				const BehaviourRespot* const respot =
					static_cast<const BehaviourRespot*>(m_hitRacers[i]->m_respotStateMachine.FindState(StateID_BehaviourRespot));
				if (respot != 0 && respot->m_reason == RespotReason_Triggered)
				{
					m_pObject = 0;
					m_following = true;
					m_trackingRacer = 1;
					m_blend = 1.0f;
					m_pRacer = m_hitRacers[i];
					SlSimdMath::SlMat::Identity().Store(m_matrix);
					m_distance = kFollowRacerTime;
					m_lastPosition = m_pRacer->GetPhysPosition();
					break;
				}
			}
		}
		else
		{
			m_hitRacerCount = 0;
		}
	}
	if (!m_following)
	{
		EnsureWindowIsDisabled();
		return;
	}

	const Racer* const player = RaceHandler::GetRacerOfControlType(EControlType_Pad1);
	if (player != 0)
	{
		const SePtr<SeWindowNode> viewport(RaceHandler::m_pWorld->m_pCameraManager->GetViewportForRacer(player).Get());
		if (viewport.Get() != 0 && ms_pDRCWindow.Get() != 0)
		{
			ms_pDRCWindow->m_renderMask = viewport->m_renderMask;
		}
	}

	const unsigned int mode = m_trackingRacer;
	if (mode == 0)
	{
		switch (GetRealWeaponType(m_pObject))
		{
		case kCameraKind_RCMissile:
		case kCameraKind_FirstPlace:
		case kCameraKind_Flippy:
		{
			EnsureWindowIsEnabled();
			if (RaceHandler::m_pTrack != 0)
			{
				RaceHandler::m_pTrack->UpdateTrackPortals(ms_pDRCWindow->m_renderMask, m_pObject->m_tracker.GetTrackDist(), 5);
			}
			SlSimdMath::SlMatrix4 target = GetWeaponTrackMatrix(m_pObject);
			if (m_resetWeaponMatrix)
			{
				m_resetWeaponMatrix = 0;
				SlSimdMath::SlMat(target).Store(m_lastWeaponMatrix);
			}
			SlSimdMath::SlMatrix4 blended;
			const float dt = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
			SlSimdMath::SlMat(BlendMatrices(target, m_lastWeaponMatrix, blended, SeTickRate::Kept(kWeaponMatrixRate, dt))).Store(m_lastWeaponMatrix);
			// (the blend shortens the up by the forward's length squared; by the time here, not once a tick)
			const float shortened = SlSimdMath::LengthSq3(SlSimdMath::SlVec(blended.row[2])).X();
			if (shortened > 0.0f)
			{
				(SlSimdMath::SlVec::Splat(powf(shortened, 60.0f * dt - 1.0f)) * SlSimdMath::SlVec(blended.row[1])).Store(m_lastWeaponMatrix.row[1]);
			}
			m_lastWeaponMatrix.row[3] = target.row[3];
			const WeaponObject* const weapon = m_pObject;
			const int weaponType = GetRealWeaponType(weapon);
			const int kind = weaponType == kCameraKind_Firework || weaponType == kCameraKind_Mine ? 2 : 0;
			const CameraOffset& table = g_WeaponCamera_Offsets[kind];
			CameraOffset offset;
			offset.m_back = weapon->m_modelScale * table.m_back;
			offset.m_backNoise = table.m_backNoise;
			offset.m_up = weapon->m_modelScale * table.m_up;
			offset.m_upNoise = table.m_upNoise;
			offset.m_lookAhead = table.m_lookAhead;
			TrackObject(m_lastWeaponMatrix, offset);
			m_offset = offset;
			return;
		}
		}
	}
	if (mode == 1)
	{
		EnsureWindowIsEnabled();
		if (RaceHandler::m_pTrack != 0)
		{
			RaceHandler::m_pTrack->UpdateTrackPortals(ms_pDRCWindow->m_renderMask, m_pRacer->m_lineTracker.GetTrackDist(), 5);
		}
		const SlSimdMath::SlMatrix4& world = m_pRacer->GetEntity(eVehicleType_Current)->m_world;
		SlSimdMath::SlMatrix4 target;
		target.row[0] = world.row[0];
		target.row[1] = world.row[1];
		target.row[2] = world.row[2];
		target.row[3] = m_pRacer->GetPhysPosition();
		m_blend = static_cast<float>(SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime * kRacerEaseRate + m_blend);
		if (m_blend >= 1.0f)
		{
			m_blend = 1.0f;
		}
		const float angle = static_cast<float>(m_blend * static_cast<double>(kPi));
		const float wave = cosf(angle);
		const float t = 1.0f - (wave + 1.0f) * 0.5f;
		SlSimdMath::SlMatrix4 blended;
		SlSimdMath::SlMat(BlendMatrices(m_matrix, target, blended, t)).Store(target);
		TrackObject(target, CameraOffset::BlendOffsets(g_WeaponCamera_Offsets[1], m_offset, t));
		const float left = m_distance - SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
		m_distance = left;
		if (!(left < 0.0f))
		{
			return;
		}
		m_pObject = 0;
		m_pRacer = 0;
		m_following = false;
	}
	EnsureWindowIsDisabled();
}

void WeaponCamera::OnDelete()
{
}

void WeaponCamera::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
}
