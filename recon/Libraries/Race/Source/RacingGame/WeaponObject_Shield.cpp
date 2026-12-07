#include "CharacterHashes.h"
#include "Libraries/Race/Source/GameEffectAnimation.h"
#include "WeaponHelpers.h"
#include "WeaponObject.h"
#include "WeaponObject_Shield.h"
#include "Libraries/Race/Source/WeaponSetupManager.h"
#include "Libraries/Race/Source/WeaponSetup.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include "Libraries/Race/Source/GenHashTable_FruitMachineAwards.h"
#include "CameraManager.h"
#include "GameEffectParticleSystem.h"
#include "GameEffectsManager.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"

#include "Libraries/Race/Source/CarRaceStats.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeRender/Common/SeCamera.h"
#include "SeParticle/Common/SeParticleSystem.h"
#include "SeRender/Common/SeWindow.h"
#include "Libraries/Race/Source/StatusEffect.h"
#include "Libraries/Race/Source/WeaponManager.h"
#include "Libraries/Race/Source/World.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "ShieldManager.h"
#include "Libraries/Race/Source/HUDManager.h"

#include "Libraries/Race/Source/GameConfig.h"
#include <math.h>
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimdFloat.h"
#include "GameCamera.h"
#include "SlPhysics/Common/Camera/SlCameraBase.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeRender/Common/SeEntity.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeGraphNodeVisit.h"
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/RacingGame/GameStringHashes.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

float g_Shield_HoverLift = -0.3f;                                            // 0x00B9256C

unsigned int g_SeEntityRootGloveModelHash = FnvHashString("assets/default/weapons/scenes/glove_entity.mb:se_entity_root_glove.model");                             // 0x00C4CBCC
unsigned int g_SeEntityRootSupergloveModelHash = FnvHashString("assets/default/weapons/scenes/superglove_entity.mb:se_entity_root_superglove.model");                        // 0x00C4CBD0
unsigned int g_WeaponOnAnimHash_2 = FnvHashString("assets/default/weapons/scenes/glove_entity.mb:se_entity_root_glove|se_animator_glove|se_anim_stream_glove|weapon_on.anim");                                     // 0x00C4CBD4
unsigned int g_WeaponIdleAnimHash_2 = FnvHashString("assets/default/weapons/scenes/glove_entity.mb:se_entity_root_glove|se_animator_glove|se_anim_stream_glove|weapon_idle.anim");                                   // 0x00C4CBD8
unsigned int g_WeaponLeftAnimHash = FnvHashString("assets/default/weapons/scenes/glove_entity.mb:se_entity_root_glove|se_animator_glove|se_anim_stream_glove|weapon_left.anim");                                     // 0x00C4CBDC
unsigned int g_WeaponFrontAnimHash = FnvHashString("assets/default/weapons/scenes/glove_entity.mb:se_entity_root_glove|se_animator_glove|se_anim_stream_glove|weapon_front.anim");                                    // 0x00C4CBE0
unsigned int g_WeaponRightAnimHash = FnvHashString("assets/default/weapons/scenes/glove_entity.mb:se_entity_root_glove|se_animator_glove|se_anim_stream_glove|weapon_right.anim");                                    // 0x00C4CBE4
unsigned int g_WeaponRearAnimHash = FnvHashString("assets/default/weapons/scenes/glove_entity.mb:se_entity_root_glove|se_animator_glove|se_anim_stream_glove|weapon_rear.anim");                                     // 0x00C4CBE8
unsigned int g_BlockleftAnimHash = FnvHashString("assets/default/weapons/scenes/glove_entity.mb:se_entity_root_glove|se_animator_glove|se_anim_stream_glove|blockleft.anim");                                      // 0x00C4CBEC
unsigned int g_BlockrightAnimHash = FnvHashString("assets/default/weapons/scenes/glove_entity.mb:se_entity_root_glove|se_animator_glove|se_anim_stream_glove|blockright.anim");                                     // 0x00C4CBF0
unsigned int g_BlockfrontAnimHash = FnvHashString("assets/default/weapons/scenes/glove_entity.mb:se_entity_root_glove|se_animator_glove|se_anim_stream_glove|blockfront.anim");                                     // 0x00C4CBF4
unsigned int g_BlockrearAnimHash = FnvHashString("assets/default/weapons/scenes/glove_entity.mb:se_entity_root_glove|se_animator_glove|se_anim_stream_glove|blockrear.anim");                                      // 0x00C4CBF8
unsigned int g_ShieldAnimNearlyoffAnimHash = FnvHashString("assets/default/weapons/scenes/glove_entity.mb:se_entity_root_glove|se_animator_glove|se_anim_stream_glove|shield_anim_nearlyoff.anim");                            // 0x00C4CBFC
unsigned int g_WeaponOffAnimHash = FnvHashString("assets/default/weapons/scenes/glove_entity.mb:se_entity_root_glove|se_animator_glove|se_anim_stream_glove|weapon_off.anim");                                      // 0x00C4CC00

// GetDefaultScaleForVehicle: the setup's model scale for the racer's drive mode (land, air, sea;
// 1 without a racer). HandleEntityChange: the effect follows the racer's vehicle entity (kind 4,
// remembered in m_pVehicleEntity). ForceGloveToBack: whether the effect is in a hit animation
// (2 .. 9, or the break 11 before it ended).
float WeaponObject_Shield::GetDefaultScaleForVehicle()
{
	const Racer* const racer = m_pWeapon->m_pOwnerRacer;
	if (racer != 0)
	{
		switch (racer->m_driveMode)
		{
		case ::eDriveMode_Car:
			return m_pSetup->m_modelScaleLand;
		case ::eDriveMode_Plane:
			return m_pSetup->m_modelScaleAir;
		case ::eDriveMode_Boat:
			return m_pSetup->m_modelScaleSea;
		}
	}
	return 1.0f;
}

void WeaponObject_Shield::HandleEntityChange()
{
	Racer* const racer = m_pWeapon->m_pOwnerRacer;
	if (racer == 0)
	{
		return;
	}
	if (racer->GetEntity(::eVehicleType_Current) != m_pVehicleEntity)
	{
		m_pWeapon->m_pAnimation->SetParent(racer->GetEntity(::eVehicleType_Current));
	}
	m_pVehicleEntity = racer->GetEntity(::eVehicleType_Current);
}

int WeaponObject_Shield::ForceGloveToBack()
{
	const int animation = m_pWeapon->m_pAnimation->m_current;
	if (static_cast<unsigned int>(animation - 2) > 7 && (animation != 0xB || m_breakPlayed != 0))
	{
		return 0;
	}
	return 1;
}

// Destroy: a shield with its effect ends it (the animation's options = 1); unless it was caught
// the racer's shielded status (8) clears and, unless its off sounds played already, the shield's
// end sounds (4 and 3) and rumble (5) play. Its glove particles stop and its render entry goes
// back to the shield manager.
void WeaponObject_Shield::Destroy()
{
	WeaponObject* const weapon = m_pWeapon;
	Racer* const racer = weapon->m_pOwnerRacer;
	if (weapon->m_pAnimation != 0)
	{
		weapon->m_pAnimation->m_options = GameEffectAnimation::kOption_EndWithAnimations;
		m_pWeapon->m_pAnimation = 0;
		if (m_caught == 0)
		{
			racer->m_statusController.ClearStatus(::status_Shield);
		}
		if (m_offPlayed == 0)
		{
			m_pWeapon->PlaySound(::kPlay_FadeAway, AudioNodesType_Weapon, 0, 1);
			m_pWeapon->PlaySound(::kStop_ActiveLoop, AudioNodesType_Weapon, 0, 1);
			racer->PostRumbleEvent(::kStop_Pulse_Light_Loop, 0);
		}
	}
	WeaponHelpers::StopParticleSystem(m_pGloveFx);
	g_ShieldManager.RemoveEntry(m_pRenderEntry);
}

// 0x007E11E0: the angle from a toward b by the fraction t, both first brought into 0 .. 2 pi and
// the short way round.
void ShieldLerpAngle(float* out, float a, float b, float t)
{
	while (a < 0.0f)
	{
		a += kTwoPi;
	}
	while (a >= kTwoPi)
	{
		a -= kTwoPi;
	}
	while (b < 0.0f)
	{
		b += kTwoPi;
	}
	while (b >= kTwoPi)
	{
		b -= kTwoPi;
	}
	const float d = b - a;
	const float size = !(d > 0.0f) ? -d : d;
	if (kPi < size)
	{
		const float turn = !(0.0f > a - b) ? 1.0f : -1.0f;
		*out = a + t * (turn * kTwoPi + d);
		return;
	}
	*out = a + t * d;
}

namespace
{
	// the absorb effect sits at the racer with the camera's axes (X mirrored in mirror mode). An anonymous-namespace
	// function of the original
	// kept: a function of the original's anonymous namespace
	void UpdateAbsorbEffectTransform(GameEffectParticleSystem* effect, Racer* racer)
	{
		using namespace SlSimdMath;
		if (effect == 0 || racer == 0 || racer->GetPhysicsBody() == 0)
		{
			return;
		}
		const SePtr<SeWindowNode> window(RaceHandler::m_pWorld->m_pCameraManager->GetViewportForRacer(racer).Get());
		if (window.Get() == 0)
		{
			return;
		}
		const SePtr<SeInstanceCameraNode> camera(window->m_pCamera.Get());
		if (camera.Get() != 0)
		{
			if (g_GameConfig.m_mirrored != 0)
			{
				SlMatrix4R m;
				const SlVec x(-1.0f, 0.0f, 0.0f, 0.0f);
				const SlVec y(0.0f, 1.0f, 0.0f, 0.0f);
				const SlVec z(0.0f, 0.0f, 1.0f, 0.0f);
				const SlVec w(0.0f, 0.0f, 0.0f, 1.0f);
				x.Store(m.row[0]);
				y.Store(m.row[1]);
				z.Store(m.row[2]);
				w.Store(m.row[3]);
				const SlVec r0 = Transform(x, camera->m_world);
				const SlVec r1 = Transform(y, camera->m_world);
				const SlVec r2 = Transform(z, camera->m_world);
				const SlVec r3 = Transform(w, camera->m_world);
				r0.Store(m.row[0]);
				r1.Store(m.row[1]);
				r2.Store(m.row[2]);
				r3.Store(m.row[3]);
				SlVec(racer->GetPhysicsBody()->m_shapeTransform.row[3]).Store(m.row[3]);
				effect->SetParticleSystemWorldTransform(m.AsMatrix4(), 0);
			}
			else
			{
				SlMatrix4R m(SlMatrix4R::At(&camera->m_world));
				SlVec(racer->GetPhysicsBody()->m_shapeTransform.row[3]).Store(m.row[3]);
				effect->SetParticleSystemWorldTransform(m.AsMatrix4(), 0);
			}
		}
	}
}

// OnAbsorbWeapon: the shield's racer, when it is a player (its view not -1), gets the absorb
// effect on screen (0x1DBA5FF9 under the weapon manager's effects node, shown only to that racer
// and following its camera) in a one-player party, and its HUD's absorb message (0x27); then the
// scoring event HASH_Score_TechnicalCaughtWeapon.
void WeaponObject_Shield::OnAbsorbWeapon()
{
	Racer* const racer = m_pWeapon->m_pOwnerRacer;
	if (racer == 0)
	{
		return;
	}
	const int player = static_cast<int>(racer->m_view);
	if (player != -1)
	{
		if (g_GameConfig.m_numLocal == 1)
		{
			GameEffectParticleSystem*& effect = m_params.m_pAbsorbFx;
			WeaponHelpers::CreateParticleSystem(effect, GameEffectHash_GloveABSORB_01, SePtr<SeInstanceNode>(static_cast<SeInstanceNode*>(RaceHandler::m_pWorld->m_pWeaponManager->m_pEffectsNode)), 2.0f);
			if (effect != 0)
			{
				{
					const SePtr<SeGraphNode> system(*effect->GetSystem());
					RacerHelpers::REC_DisableOnWindows(system, racer, 1);
				}
				UpdateAbsorbEffectTransform(effect, m_pWeapon->m_pOwnerRacer);
			}
		}
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_SOUND_NEW_WEAPON, racer->m_view, 0, 0);
	}
	racer->HandleScoringMessage(HASH_Score_TechnicalCaughtWeapon, 0, 1);
}

// OnWorldUpdate: the hit particles follow the locator (its world matrix) and the absorb screen
// effect the racer's camera.
void WeaponObject_Shield::OnWorldUpdate(float)
{
	GameEffectParticleSystem* const catcher = m_params.m_pHitFx;
	if (catcher != 0 && m_params.m_locator.Get() != 0)
	{
		catcher->SetParticleSystemWorldTransform(static_cast<SeInstanceTransformNode*>(m_params.m_locator.Get())->m_world, 0);
	}
	UpdateAbsorbEffectTransform(m_params.m_pAbsorbFx, m_pWeapon->m_pOwnerRacer);
}

// Update: the shield follows its racer (the weapon's position; a held one keeps its full time),
// wobbles its scale (by sin(4 t) and shrinking in the last second), plays its fading animation
// (10) once below the nearly-off time and, below the off time, its end sounds and rumble once
// (m_offPlayed) with its glove particles stopped and the break (11) after the fade
// (m_breakPlayed). While it lasts, with an effect and a vehicle, it builds one frame per player
// view (m_frames, m_count of them): turned about up toward where the view sees it (the drift aim
// for the owner, otherwise from the viewer's camera; eased by 0.2 unless snapping, m_snapAngles),
// scaled for the vehicle (the weapon's model scale) and lifted for hover cars. A single view
// drives the effect's root directly (its local matrix, then OnUpdateWorldTransform) and
// the frames go to the shield manager with their windows.
void WeaponObject_Shield::Update(float)
{
	Racer* const owner = m_pWeapon->m_pOwnerRacer;
	if (owner == 0)
	{
		return;
	}
	if (m_keepFullTime != 0)
	{
		m_pWeapon->m_age = m_pSetup->m_time;
	}
	{
		const SlSimdMath::SlVector4& position = owner->GetPhysPosition();
		SlSimdMath::SlVector4& at = m_pWeapon->m_position;
		at = position;
	}
	WeaponObject* weapon = m_pWeapon;
	float& left = weapon->m_age;
	float& wobble = weapon->m_scale;
	wobble = sinf(left * 4.0f) * 0.025f + wobble;
	if (left < 1.0f)
	{
		wobble = wobble * left;
	}
	const WeaponSetup_Shield* const setup = m_pSetup;
	GameEffectAnimation* effect = weapon->m_pAnimation;
	if (left < setup->m_nearlyOffTimeRemaining && m_caught == 0 && effect != 0 && effect->m_current == 1 && m_fadePlayed == 0)
	{
		effect->PlayAnimation(10, true);
		m_fadePlayed = 1;
	}
	if (left < setup->m_offTimeRemaining)
	{
		if (m_offPlayed == 0)
		{
			weapon->PlaySound(::kPlay_FadeAway, AudioNodesType_Weapon, 1, 1);
			m_pWeapon->PlaySound(::kStop_ActiveLoop, AudioNodesType_Weapon, 0, 1);
			owner->PostRumbleEvent(::kStop_Pulse_Light_Loop, 0);
			m_offPlayed = 1;
		}
		WeaponHelpers::StopParticleSystem(m_pGloveFx);
		effect = m_pWeapon->m_pAnimation;
		if (effect != 0 && effect->m_current == 10)
		{
			effect->PlayAnimation(0xB, m_caught == 0);
			m_breakPlayed = 1;
		}
	}
	if (m_pWeapon->m_age < 0.0f)
	{
		return;
	}
	SeWindowNode* windows[4] = { 0, 0, 0, 0 };
	if (m_pWeapon->m_pAnimation != 0)
	{
		HandleEntityChange();
		if (m_pWeapon->m_pAnimation->m_pRoot != 0 && owner->GetEntity(::eVehicleType_Current) != 0)
		{
			m_count = 0;
			const int active = RaceHandler::m_iNumActiveRacers;
			for (int r = 0; r < active; ++r)
			{
				if (RaceHandler::m_ppCar == 0 || r < 0 || r >= RaceHandler::m_iNumCarsInRace)
				{
					continue;
				}
				Racer* const viewer = RaceHandler::m_ppCar[r];
				if (viewer == 0 || static_cast<int>(viewer->m_view) < 0)
				{
					continue;
				}
				const int slot = m_count;
				float& target = m_params.m_targetAngle[slot];
				float& current = m_params.m_angle[slot];
				int snap = 0;
				float angle = 0.0f;
				if (viewer == m_pWeapon->m_pOwnerRacer)
				{
					if (owner->IsDrifting() != 0)
					{
						const SlSimdMath::SlVector4 side = owner->GetPhysicsBody()->m_shapeTransform.row[0];
						const SlSimdMath::SlVector4 forward = owner->GetPhysicsBody()->m_shapeTransform.row[2];
						const SlSimdMath::SlVector4 aim = WeaponHelpers::GetIdealFireDirection(*owner->GetPhysicsBody(), 0.7f);
						// the signed angle of the direction from the forward row, by the side row
						float along = SlSimdMath::Dot3(SlSimdMath::SlVec(aim), SlSimdMath::SlVec(forward)).X();
						along = along < -1.0f ? -1.0f : (along > 1.0f ? 1.0f : along);
						const float turn = acosf(along);
						float across = SlSimdMath::Dot3(SlSimdMath::SlVec(aim), SlSimdMath::SlVec(side)).X();
						across = across < -1.0f ? -1.0f : (across > 1.0f ? 1.0f : across);
						angle = (across < 0.0f ? -1.0f : 1.0f) * turn;
					}
				}
				else if (ForceGloveToBack() == 0)
				{
					using namespace SlSimdMath;
					const SlVector4 side = owner->GetPhysicsBody()->m_shapeTransform.row[0];
					const SlVector4 forward = owner->GetPhysicsBody()->m_shapeTransform.row[2];
					const SlVector4& position = owner->GetPhysPosition();
					const GameCamera* const views = viewer->m_pGameCamera;
					const SlVector4& eye = views->m_pCameras[views->m_type]->m_info.m_position;
					const SlVec d = ClearW(SlVec(position) - SlVec(eye));
					const SlVector4 direction = Normalise3(d);
					// the signed angle of the direction from the forward row, by the side row
					float along = Dot3(SlVec(direction), SlVec(forward)).X();
					along = along < -1.0f ? -1.0f : (along > 1.0f ? 1.0f : along);
					const float turn = acosf(along);
					float across = Dot3(SlVec(direction), SlVec(side)).X();
					across = across < -1.0f ? -1.0f : (across > 1.0f ? 1.0f : across);
					angle = (across < 0.0f ? -1.0f : 1.0f) * turn;
				}
				else
				{
					snap = 1;
				}
				m_params.m_targetAngle[slot] = angle;
				target = 0.0f;
				current = 0.0f;
				m_pWeapon->m_modelScale = GetDefaultScaleForVehicle();
				ShieldLerpAngle(&current, current, target, 0.2f);
				if (m_snapAngles != 0 || snap != 0)
				{
					current = target;
				}
				using namespace SlSimdMath;
				SlMatrix4 turn;
				turn.row[0] = SlVec(g_SlMatrix4_Identity.row[0]);
				turn.row[1] = SlVec(g_SlMatrix4_Identity.row[1]);
				turn.row[2] = SlVec(g_SlMatrix4_Identity.row[2]);
				turn.row[3] = SlVec(g_SlMatrix4_Identity.row[3]);
				SlMatrix_RotateLocalY(current, turn);
				SlMatrix4 scaled;
				scaled.row[0] = SlVec(g_SlMatrix4_Identity.row[0]);
				scaled.row[1] = SlVec(g_SlMatrix4_Identity.row[1]);
				scaled.row[2] = SlVec(g_SlMatrix4_Identity.row[2]);
				scaled.row[3] = SlVec(g_SlMatrix4_Identity.row[3]);
				const WeaponObject* const sized = m_pWeapon;
				WeaponObject::CreateScaleModel(&scaled, SimdFloatArg(SlVector4(SlVec(_mm_load_ss(&sized->m_modelScale)))),
					SimdFloatArg(SlVector4(SlVec(_mm_load_ss(&sized->m_modelScale)))),
					SimdFloatArg(SlVector4(SlVec(_mm_load_ss(&sized->m_modelScale)))));
				const SlMat product = Multiply(SlMat(turn), scaled);
				SlVector4 translation = product.r[3];
				const Racer* const racer = m_pWeapon->m_pOwnerRacer;
				if (racer->m_pRacerInfo->m_hash == HASH_shogun && racer->m_driveMode == ::eDriveMode_Plane)
				{
					translation.Z() = translation.Z() + g_Shield_HoverLift;
				}
				SlMatrix4& frame = m_frames[m_count];
				frame.row[0] = product.r[0];
				frame.row[1] = product.r[1];
				frame.row[2] = product.r[2];
				frame.row[3] = SlVec(translation);
				{
					const SePtr<SeWindowNode> window = RaceHandler::m_pWorld->m_pCameraManager->GetViewportForRacer(viewer);
					windows[m_count] = window.Get();
				}
				++m_count;
			}
			if (m_count == 1)
			{
				SeInstanceTransformNode* const node = m_pWeapon->m_pAnimation->m_pRoot;
				SlSimdMath::SlMatrix4& frame = m_frames[0];
				using namespace SlSimdMath;
				SlMatrix4& local = node->m_local;
				local.row[0] = SlVec(frame.row[0]);
				local.row[1] = SlVec(frame.row[1]);
				local.row[2] = SlVec(frame.row[2]);
				local.row[3] = SlVec(frame.row[3]);
				node->m_bLocalChanged = 1;
				node->SignalDirty();
				if (SeNodeBase::ms_SystemIsInEditMode != 0)
				{
					SlMatrix4& initial = node->m_initialMatrix;
					initial.row[0] = SlVec(local.row[0]);
					initial.row[1] = SlVec(local.row[1]);
					initial.row[2] = SlVec(local.row[2]);
					initial.row[3] = SlVec(local.row[3]);
				}
				m_pWeapon->m_pAnimation->m_pRoot->OnUpdateWorldTransform();
				frame.row[0] = SlVec(cXAxis);
				frame.row[1] = SlVec(cYAxis);
				frame.row[2] = SlVec(cZAxis);
				frame.row[3] = SlVec(cWAxis);
			}
			g_ShieldManager.SubmitWindows(m_pRenderEntry, m_frames, windows);
		}
	}
	m_snapAngles = 0;
}

// The constructor clears the shield (its params, the weapon and setup .. m_breakPlayed, the render
// entry, m_fadePlayed) with one shield; the destructor lets go of the params' node.
WeaponObject_Shield::WeaponObject_Shield()
{
	m_pSetup = 0;
	m_pWeapon = 0;
	m_pVehicleEntity = 0;
	m_hitCount = 0;
	m_offPlayed = 0;
	m_breakPlayed = 0;
	m_pRenderEntry = 0;
	m_fadePlayed = 0;
	m_numShields = 1;
}

WeaponObject_Shield::~WeaponObject_Shield()
{
}

// Init_Shield: for a weapon with a racer the shield takes its setup (the launch type, surface 3)
// and its state starts over (the shield count from the setup, the weapon's time and its lifetime
// from it, the scale = 2); the racer is shielded (status 8 for ever) and rumbles (4); the params
// are cleared; the four view frames and the shield matrix become the identity; and the full time
// is kept unless a boat, plane or car racer of fruit item 0xAF88F454.
void WeaponObject_Shield::Init_Shield(WeaponLaunchProperties* launch)
{
	WeaponObject* weapon = m_pWeapon;
	if (weapon->m_pOwnerRacer == 0)
	{
		return;
	}
	const unsigned int type = static_cast<unsigned int>(launch->m_type);
	const WeaponSetup_Shield* const setup = WeaponHelpers::GetWeaponSetupManager()->GetShieldSetup(static_cast<WeaponType>(type), WeaponSurfaceTypes_None);
	m_pSetup = setup;
	m_pVehicleEntity = 0;
	m_hitCount = 0;
	m_offPlayed = 0;
	m_breakPlayed = 0;
	m_keepFullTime = 0;
	m_caught = 0;
	m_numShields = setup->m_numShields;
	m_fadePlayed = 0;
	weapon = m_pWeapon;
	weapon->m_age = setup->m_time;
	weapon->m_lifetime = weapon->m_age;
	weapon->m_scale = 2.0f;
	weapon->m_pOwnerRacer->m_statusController.SetStatus(::status_Shield, kStatusForever);
	m_pWeapon->m_pOwnerRacer->PostRumbleEvent(::kPlay_Pulse_Light_Loop, 0);
	m_params = ShieldParams();
	for (int i = 0; i < 4; ++i)
	{
		SlSimdMath::StoreIdentity(m_frames[i]);
	}
	m_count = 1;
	m_pRenderEntry = 0;
	m_pGloveFx = 0;
	m_snapAngles = 1;
	SlSimdMath::StoreIdentity(m_shieldMatrix);
	const Racer* const racer = m_pWeapon->m_pOwnerRacer;
	const int control = racer->m_control;
	if (control != EControlType_AI && control != EControlType_RemoteAI && control != EControlType_Remote &&
		static_cast<unsigned int>(racer->m_pRacerStats->m_fruitItem) == FM_SUPERGLOVE)
	{
		m_keepFullTime = 1;
	}
}

// Hit(at, absorbed): a hit takes one of the shield's shields. With its effect, the hit sounds
// (4, 3, 6) and rumble (5) play (and a car, boat or plane of fruit item 0xAF88F454 stops keeping
// its full time); the hit animation is picked by where the hit came from against the racer's
// facing (the body's forward row: front 3, back 5, the sides 2 / 4 by the cross product; four
// more when not absorbed). With shields left the shield plays its start (when absorbed) and loop
// and keeps at least its minimum time; without, an unabsorbed hit plays the break (11). An effect
// with a root then restarts its hit particles (Stop ends the old ones) at the locator (found
// once), under the weapon manager's effects node.

int WeaponObject_Shield::Hit(const SlSimdMath::SlVector4& at, unsigned int absorbed)
{
	WeaponObject* const weapon = m_pWeapon;
	Racer* const racer = weapon->m_pOwnerRacer;
	--m_numShields;
	if (weapon->m_pAnimation == 0)
	{
		return m_numShields > 0;
	}
	weapon->PlaySound(::kPlay_FadeAway, AudioNodesType_Weapon, 0, 1);
	m_pWeapon->PlaySound(::kStop_ActiveLoop, AudioNodesType_Weapon, 0, 1);
	m_pWeapon->PlaySound(::kPlay_PerformAction, AudioNodesType_Weapon, 0, 1);
	racer->PostRumbleEvent(::kStop_Pulse_Light_Loop, 0);
	const int control = racer->m_control;
	if (control != EControlType_AI && control != EControlType_RemoteAI && control != EControlType_Remote &&
		static_cast<unsigned int>(racer->m_pRacerStats->m_fruitItem) == FM_SUPERGLOVE)
	{
		m_keepFullTime = 0;
	}
	const SlSimdMath::SlVector4& position = racer->GetPhysPosition();
	const SlSimdMath::SlVector4 d = SlSimdMath::Normalise3(SlSimdMath::SlVec(at) - SlSimdMath::SlVec(position));
	SlSimdMath::SlVector4 forward = racer->GetPhysicsBody()->m_shapeTransform.row[2];
	const float dot = SlSimdMath::Dot3(SlSimdMath::SlVec(racer->GetPhysicsBody()->m_shapeTransform.row[2]),
		SlSimdMath::SlVec(d)).X();
	unsigned int animation;
	if (dot > 0.707f)
	{
		animation = absorbed == 0 ? 7 : 3;
	}
	else if (dot < -0.707f)
	{
		animation = absorbed == 0 ? 9 : 5;
	}
	else
	{
		forward = SlSimdMath::Cross3(SlSimdMath::SlVec(forward), SlSimdMath::SlVec(d));
		const float side = forward.Y();
		animation = !(side > 0.0f) ? (absorbed == 0 ? 8 : 4) : (absorbed == 0 ? 6 : 2);
	}
	GameEffectAnimation* const effect = m_pWeapon->m_pAnimation;
	effect->PlayAnimation(animation, false);
	if (m_numShields <= 0)
	{
		if (absorbed == 0)
		{
			m_pWeapon->m_pAnimation->PlayAnimation(0xB, true);
		}
	}
	else
	{
		if (absorbed != 0)
		{
			m_pWeapon->m_pAnimation->PlayAnimation(0, true);
		}
		m_pWeapon->m_pAnimation->PlayAnimation(1, true);
		WeaponObject* const owner = m_pWeapon;
		const float minimum = m_pSetup->m_minShieldTime;
		float& left = owner->m_age;
		left = !(left > minimum) ? minimum : left;
	}
	SeGraphNode* const root = m_pWeapon->m_pAnimation->m_pRoot;
	if (root == 0)
	{
		return m_numShields > 0;
	}
	if (m_params.m_pHitFx != 0)
	{
		m_params.m_pHitFx->Stop();
		m_params.m_pHitFx = 0;
	}
	SePtr<SeNodeBase>& locator = m_params.m_locator;
	if (locator.Get() == 0)
	{
		const SePtr<SeGraphNode> found = root->FindNodeByName("se_locator_catch_fx_pos");
		const SePtr<SeNodeBase> copy(found.Get());
		locator = copy;
		if (locator.Get() == 0)
		{
			return m_numShields > 0;
		}
	}
	const SePtr<SeInstanceNode> parent(static_cast<SeInstanceNode*>(RaceHandler::m_pWorld->m_pWeaponManager->m_pEffectsNode));
	if (parent.Get() != 0)
	{
		WeaponHelpers::CreateParticleSystem(m_params.m_pHitFx, GameEffectHash_GloveSHOCKWAVE_01, parent, 2.0f);
	}
	return m_numShields > 0;
}

// AddParticleFX: a catching shield (type 0x26) without its glove particles finds its locator once
// ("se_locator_catch_fx_pos" under the effect's root) and, with the weapon manager's effects node
// and a single local player, takes a glove effect (0x1A219499) from the pool: reparented to the
// locator when not already under the effects node, restarted, started and lasting a long time.
void WeaponObject_Shield::AddParticleFX()
{
	if (m_pWeapon->m_type != ::kWPN_SUPER_GLOVE || m_pGloveFx != 0)
	{
		return;
	}
	SePtr<SeNodeBase>& locator = m_params.m_locator;
	if (locator.Get() == 0)
	{
		SeGraphNode* const root = m_pWeapon->m_pAnimation->m_pRoot;
		const SePtr<SeGraphNode> found = root->FindNodeByName("se_locator_catch_fx_pos");
		const SePtr<SeNodeBase> copy(found.Get());
		locator = copy;
	}
	const SePtr<SeNodeBase> parent(RaceHandler::m_pWorld->m_pWeaponManager->m_pEffectsNode);
	if (parent.Get() != 0 && RaceHandler::GetNumLocalHumanRacers() == 1)
	{
		GameEffectParticleSystem* const effect = static_cast<GameEffectParticleSystem*>(RaceHandler::m_pWorld->m_pEffectsManager->GetFreeFromPool(GameEffectHash_SuperGloveMagic));
		m_pGloveFx = effect;
		if (effect != 0)
		{
			if (*effect->GetSystem() != 0)
			{
				const SeGraphNode* const system = *m_pGloveFx->GetSystem();
				if (system->GetParent().Get() != parent.Get())
				{
					m_pGloveFx->Reparent(static_cast<SeInstanceNode*>(m_params.m_locator.Get()));
				}
			}
			m_pGloveFx->Restart();
			m_pGloveFx->Start(0.0f);
			m_pGloveFx->SetDuration(1000000.0f);
		}
	}
}
// The shield keeps its weapon object (m_pWeapon: the weapon type, the time left m_age, the effect
// animation) and its setup (m_pSetup: the shield count and the two "nearly off" / "off" times).
// Extending it with another shield of type 0x26 while it is a 0x17 one ends it and plays the
// effect (m_caught). Otherwise, with an effect, a shield below its off time plays the start (0)
// then the loop (1, looping) and adds its particles, one below its nearly-off time plays the loop;
// the 0x26 type takes the setup's shield count and the time is refilled from the weapon setup
// (surface 3).
// Names from the original where it has them
// (GetDefaultScaleForVehicle, HandleEntityChange, ForceGloveToBack, ShieldParams,
// UpdateAbsorbEffectTransform in an anonymous namespace); the member names are assumed.

int WeaponObject_Shield::ExtendTime(unsigned int type)
{
	if (type == ::kWPN_SUPER_GLOVE && m_pWeapon->m_type == ::kWPN_SHIELD)
	{
		m_pWeapon->SetKill(0);
		m_pWeapon->m_pAnimation->StopAllAnimation();
		m_caught = 1;
		return 0;
	}
	GameEffectAnimation* const effect = m_pWeapon->m_pAnimation;
	if (effect == 0)
	{
		return 0;
	}
	const WeaponSetup_Shield* const setup = m_pSetup;
	if (m_pWeapon->m_age < setup->m_offTimeRemaining)
	{
		effect->PlayAnimation(0, false);
		m_pWeapon->m_pAnimation->PlayAnimation(1, true);
		AddParticleFX();
	}
	else if (m_pWeapon->m_age < setup->m_nearlyOffTimeRemaining)
	{
		effect->PlayAnimation(1, false);
	}
	if (m_pWeapon->m_type == ::kWPN_SUPER_GLOVE && type == ::kWPN_SUPER_GLOVE)
	{
		m_numShields = m_pSetup->m_numShields;
	}
	const WeaponSetup_Shield* const refill = WeaponHelpers::GetWeaponSetupManager()->GetShieldSetup(static_cast<WeaponType>(type), WeaponSurfaceTypes_None);
	m_pWeapon->m_age = refill->m_time;
	return 1;
}

// The shield's params (m_params): the aim angles per view, the hit and absorb particle effects and the
// catch locator node. Its constructor clears them and lets go of any node, its copy
// copies them and takes the other's node, and its destructor lets go of the node.

WeaponObject_Shield::ShieldParams::ShieldParams()
{
	m_pAbsorbFx = 0;
	m_angle[0] = 0;
	m_pHitFx = 0;
	m_targetAngle[0] = 0;
	m_angle[3] = 0;
	m_angle[1] = 0;
	m_targetAngle[1] = 0;
	m_angle[2] = 0;
	m_targetAngle[2] = 0;
	m_targetAngle[3] = 0;
	m_locator = 0;
}

WeaponObject_Shield::ShieldParams::~ShieldParams()
{
	m_locator = 0;
}

// AddEffects: once the weapon manager runs, the glove model (the super glove unless the weapon is type 0x17) is made
// under the owner's vehicle entity with its on, idle (looped), side, block, nearly-off (looped) and off animations;
// it joins the effects, plays "on" then the idle loop and ends after its animation (option 2). The last entity below
// the model that has a scene model is the one the shield manager draws.
void WeaponObject_Shield::AddEffects(int type)
{
	Racer* const racer = m_pWeapon->m_pOwnerRacer;
	GameEffectAnimation* animation = 0;
	if (RaceHandler::m_pWorld->m_pWeaponManager->m_running == 0)
	{
		return;
	}
	animation = new (0x10) GameEffectAnimation();
	animation->Instance(type == ::kWPN_SHIELD ? g_SeEntityRootGloveModelHash : g_SeEntityRootSupergloveModelHash,
		racer->GetEntity(::eVehicleType_Current));
	animation->AddAnimation(g_WeaponOnAnimHash_2, 0);
	animation->AddAnimation(g_WeaponIdleAnimHash_2, 1);
	animation->AddAnimation(g_WeaponLeftAnimHash, 0);
	animation->AddAnimation(g_WeaponFrontAnimHash, 0);
	animation->AddAnimation(g_WeaponRightAnimHash, 0);
	animation->AddAnimation(g_WeaponRearAnimHash, 0);
	animation->AddAnimation(g_BlockleftAnimHash, 0);
	animation->AddAnimation(g_BlockfrontAnimHash, 0);
	animation->AddAnimation(g_BlockrightAnimHash, 0);
	animation->AddAnimation(g_BlockrearAnimHash, 0);
	animation->AddAnimation(g_ShieldAnimNearlyoffAnimHash, 1);
	animation->AddAnimation(g_WeaponOffAnimHash, 0);
	RaceHandler::m_pWorld->m_pEffectsManager->AddGameEffect(animation);
	animation->Start(0.0f);
	animation->PlayAnimation(0, false);
	animation->PlayAnimation(1, true);
	animation->m_options = GameEffectAnimation::kOption_KeepAlive;
	m_pWeapon->m_pAnimation = animation;
	Se_TPointerArray<SeGraphNode > entities;
	SeGraphNodeFindVisitor visitor = { &entities };
	animation->m_pRoot->VisitDecendantsThatDeriveFrom(SeInstanceEntityNode::m_SE_RTTI, visitor, 0);
	for (unsigned int i = 0; i < entities.GetSize(); ++i)
	{
		SeInstanceEntityNode* const entity = static_cast<SeInstanceEntityNode*>(entities[i]);
		if (entity->m_pSceneEntity.Get() != 0)
		{
			m_pRenderEntry = entity;
		}
	}
	AddParticleFX();
	g_ShieldManager.AddEntry(m_pRenderEntry);
}
