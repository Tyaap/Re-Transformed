#include "SeSceneGraph/Common/SeTransform.h"
#include "WeaponIconService.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Driver.h"
#include "Libraries/Race/Source/RacingGame/GameEffectsManager.h"

#include "Libraries/Race/Source/GameConfig.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeSceneGraph/Common/SeScene.h"
#include "World.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeCore/Common/SeNodeBase.inl"
#include <new>
#include "GameEffectAnimation.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "Libraries/Race/Source/Racer.h"

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "SeCore/Common/SeNodeBase.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"
#include "SlCore/Common/SlDebug.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// The icon animation keeps the sixteen weapon icon models of its effect's scene (found by name,
// WeaponIconAnim::ModelNames in the original build), shows the one of the weapon played (the table
// maps the weapon types to a model, -1: none) and hides the others.
// WeaponIconAnim::Update spins the weapon icon above a racer's head: the angle advances by the
// spin speed and wraps at 2 pi; the icon's transform is a uniform scale turned about Y by the
// angle, then oriented by the racing line under the racer (its racing-line tracker; the vehicle's
// own orientation when there is none) and placed above the vehicle (along
// the up row) or, with head tracking on, above the driver's head along that row. The effect node
// of the animation gets the transform through its setter and recomputes its world transform.

class Message;

float g_WeaponIconAnim_SpinSpeed;                                            // 0x00C4DF2C
int g_WeaponIconAnim_UseHeadTracking;                                        // 0x00C4DF30
extern const char* g_WeaponIconService_WeaponTypeNames[0x28] = {
	"kWPN_ROCKET", "kWPN_ROCKET_ALT", "kWPN_ARENA_ROCKET", "kWPN_1ST_PLACE_ATTACK_PROJECTILE",
	"kWPN_TORPEDO", "kWPN_TORPEDO_ALT", "kWPN_ARENA_TORPEDO", "kWPN_AIR_MACHINEGUN",
	"kWPN_AIR_HOMINGBOLT", "kWPN_NON_HOMING_ROCKET", "kWPN_NON_HOMING_ROCKET_ALT", "kWPN_ARENA_NON_HOMING_ROCKET",
	"kWPN_WATER_ICE_CANNON", "kWPN_WATER_ICE_CANNON_ALT", "kWPN_AIR_ICE_CANNON", "kWPN_ENEMY_LASER",
	"kWPN_ROCKET_ALLSTAR", "kWPN_FLIPPY", "kWPN_FLIPPY_ALT", "kWPN_AIR_ICE_CANNON_ALT",
	"KWPN_MAX_ROCKET_VARIENTS", "kWPN_ALLSTAR", "kWPN_BOOST", "kWPN_SHIELD",
	"kWPN_MINE", "kWPN_MINE_ALLSTAR", "kWPN_FIREWORK", "kWPN_WATER_WAVEPUSH",
	"kWPN_STARPOWERBOOST", "kWPN_SHOWBOAT", "kWPN_BLAST", "kWPN_BLAST_ALLSTAR",
	"kWPN_WARP", "kWPN_CHARGELASER", "KWPN_1ST_PLACE_ATTACK", "kWPN_NON_HOMING_STICKY",
	"KWPN_RC_HOMING_MISSILE", "kWPN_TIME", "kWPN_SUPER_GLOVE", "kWPN_PURSUIT"
};                                 // 0x00B951B0  "kWPN_ROCKET", ...
float g_WeaponIconAnim_Scale = 1.2f;                                        // 0x00B9526C  (1.2)
float g_WeaponIconAnim_Height = 1.2f;                                       // 0x00B9532C  (1.2)

namespace
{
	const unsigned int kNumWeaponTypes = kWPN_MAX_TYPES;
	const unsigned int kNumIconModels = 0x10;
}

// The service: the racer, "initialised", the icon animation and whether
// it is playing. Only computer, replay and remote racers (control 7 / 9 / 8) show the
// icon, unless the debug switch shows it for everyone.
static int EnableWeaponIconForLocalHuman;                                          // 0x00C4DF34
extern const char* g_WeaponIconModelNames[0x10] = {
	"assets/default/weapons/scenes/weapon_icons_entity.mb:se_entity_weapon_icons|se_animator_weapon_icons|se_entity_icon_ice_cannon.model", "assets/default/weapons/scenes/weapon_icons_entity.mb:se_entity_weapon_icons|se_animator_weapon_icons|se_entity_icon_charge.model", "assets/default/weapons/scenes/weapon_icons_entity.mb:se_entity_weapon_icons|se_animator_weapon_icons|se_entity_icon_shield.model", "assets/default/weapons/scenes/weapon_icons_entity.mb:se_entity_weapon_icons|se_animator_weapon_icons|se_entity_icon_boost.model",
	"assets/default/weapons/scenes/weapon_icons_entity.mb:se_entity_weapon_icons|se_animator_weapon_icons|se_entity_icon_homing.model", "assets/default/weapons/scenes/weapon_icons_entity.mb:se_entity_weapon_icons|se_animator_weapon_icons|se_entity_icon_mine.model", "assets/default/weapons/scenes/weapon_icons_entity.mb:se_entity_weapon_icons|se_animator_weapon_icons|se_entity_icon_blast.model", "assets/default/weapons/scenes/weapon_icons_entity.mb:se_entity_weapon_icons|se_animator_weapon_icons|se_entity_icon_first.model",
	"assets/default/weapons/scenes/weapon_icons_entity.mb:se_entity_weapon_icons|se_animator_weapon_icons|se_entity_icon_warp.model", 0, 0, 0,
	0, 0, 0, 0
};                            // 0x00A28320  "assets\default\weapons\scenes\..."

extern const int g_WeaponIconAnim_ModelForWeapon[0x28] = {
	4, -1, 4, 7, 4, -1, 4, -1,
	-1, 0, -1, 0, 0, -1, 0, -1,
	15, 12, 12, -1, -1, 14, 3, 2,
	5, 5, 10, -1, -1, -1, 6, 6,
	8, 1, -1, -1, 4, 9, 11, 13
};                     // 0x00A28280  model index per weapon type, -1: none
unsigned int g_SeEntityWeaponIconsModelHash = FnvHashString("assets/default/weapons/scenes/weapon_icons_entity.mb:se_entity_weapon_icons.model");                         // 0x00C4DF78
unsigned int g_WeaponiconOnAnimHash_5 = FnvHashString("assets/default/weapons/scenes/weapon_icons_entity.mb:se_entity_weapon_icons|se_animator_weapon_icons|se_anim_stream_weapon_icons|weaponicon_on.anim");                               // 0x00C4DF7C
unsigned int g_WeaponiconIdleAnimHash_5 = FnvHashString("assets/default/weapons/scenes/weapon_icons_entity.mb:se_entity_weapon_icons|se_animator_weapon_icons|se_anim_stream_weapon_icons|weaponicon_idle.anim");                             // 0x00C4DF80
unsigned int g_WeaponiconOffAnimHash_3 = FnvHashString("assets/default/weapons/scenes/weapon_icons_entity.mb:se_entity_weapon_icons|se_animator_weapon_icons|se_anim_stream_weapon_icons|weaponicon_off.anim");                              // 0x00C4DF84

void WeaponIconAnim::Stop()
{
	GameEffectAnimation* const animation = m_pEffect;
	if (animation == 0)
	{
		return;
	}
	animation->PlayAnimation(2, false);
	if (static_cast<unsigned int>(m_icon) < kNumIconModels)
	{
		SlDebugPrintfNoLevel("WeaponIconAnim::Stop - stopping anim icon=%d, uid=%s\n", m_icon,
			g_WeaponIconModelNames[m_icon]);
	}
}

WeaponIconService::~WeaponIconService()
{
}

void WeaponIconService::Deactivate()
{
	// the icon shows for an AI or remote racer (a local human one only with EnableWeaponIconForLocalHuman)
	if (m_pRacer == 0 || m_ready == 0 || (!m_pRacer->IsUnderAiControl() && m_pRacer->m_control != ::EControlType_Remote && EnableWeaponIconForLocalHuman == 0))
	{
		return;
	}
	if (m_pAnim != 0)
	{
		m_pAnim->Stop();
	}
	m_playing = 0;
}

void WeaponIconAnim::Update(float dt)
{
	GameEffectAnimation* const effect = m_pEffect;
	Racer* const racer = m_pRacer;
	if (effect == 0 || racer == 0 || effect->m_pRoot == 0 || racer->m_pDriver == 0)
	{
		return;
	}
	const float angle = g_WeaponIconAnim_SpinSpeed * dt + m_angle;
	m_angle = angle;
	if (kTwoPi < angle)
	{
		m_angle = angle - kTwoPi;
	}
	using namespace SlSimdMath;
	SlMatrix4R icon;
	SlVec(_mm_setr_ps(g_WeaponIconAnim_Scale, 0.0f, 0.0f, 0.0f)).Store(icon.row[0]);
	SlVec(_mm_setr_ps(0.0f, g_WeaponIconAnim_Scale, 0.0f, 0.0f)).Store(icon.row[1]);
	SlVec(_mm_setr_ps(0.0f, 0.0f, g_WeaponIconAnim_Scale, 0.0f)).Store(icon.row[2]);
	SlVec(cWAxis).Store(icon.row[3]);
	SlMatrix_RotateLocalY(m_angle, icon.AsMatrix4());
	const SlMatrix4& bodyMatrix = m_pRacer->GetPhysicsBody()->m_shapeTransform;
	const NavRacingLineLocation* const location = &m_pRacer->m_lineTracker.m_location;
	SlVec position;
	if (location == 0)
	{
		SlDebugPrintfNoLevel("WeaponIconAnim::Update: WARNING - no racing line available for %s, falling back to vehicle orientation\n",
			m_pRacer->m_pRacerInfo->m_pName);
		Transform(SlVec(icon.row[0]), bodyMatrix).Store(icon.row[0]);
		Transform(SlVec(icon.row[1]), bodyMatrix).Store(icon.row[1]);
		Transform(SlVec(icon.row[2]), bodyMatrix).Store(icon.row[2]);
		m_pRacer->m_pDriver->GetHeadTrackingProcNode();
		position = SlVec::Splat(g_WeaponIconAnim_Height) * bodyMatrix.row[1] + bodyMatrix.row[3];
	}
	else
	{
		SlMatrix4R surface;
		location->GetMatrixOnSurface(&surface.AsMatrix4());
		surface.row[3].w = 1.0f;
		Transform(SlVec(icon.row[0]), surface.AsMatrix4()).Store(icon.row[0]);
		Transform(SlVec(icon.row[1]), surface.AsMatrix4()).Store(icon.row[1]);
		Transform(SlVec(icon.row[2]), surface.AsMatrix4()).Store(icon.row[2]);
		if (g_WeaponIconAnim_UseHeadTracking == 0)
		{
			position = SlVec::Splat(g_WeaponIconAnim_Height) * SlVec(surface.row[1]) + bodyMatrix.row[3];
		}
		else
		{
			const HeadTrackingProcNode* const head = m_pRacer->m_pDriver->GetHeadTrackingProcNode();
			const float along = Dot3(SlVec(head->m_headPosition) - SlVec(surface.row[3]), SlVec(surface.row[1])).X() + g_WeaponIconAnim_Height;
			const SlVector4 offset = SlVec(_mm_setr_ps(0.0f, along, 0.0f, 1.0f));
			position = SlVec::Splat(offset.Y()) * SlVec(surface.row[1]) + SlVec(surface.row[3]);
		}
	}
	SeInstanceTransformNode* const node = m_pEffect->m_pRoot;
	node->SignalDirty();
	node->m_bLocalChanged = 1;
	SlMatrix4& local = node->m_local;
	SlVec(icon.row[0]).Store(local.row[0]);
	SlVec(icon.row[1]).Store(local.row[1]);
	SlVec(icon.row[2]).Store(local.row[2]);
	position.Store(local.row[3]);
	m_pEffect->m_pRoot->OnUpdateWorldTransform();
}

void WeaponIconService::UpdateServicePostIntegrate(float dt)
{
	if (m_pRacer != 0 && m_ready != 0)
	{
		m_pAnim->Update(dt);
	}
}

// The icon model of an index (none past the sixteen).
SePtr<SeNodeBase > WeaponIconAnim::GetModel(unsigned int index) const
{
	if (index < kNumIconModels)
	{
		return m_models[index];
	}
	return SePtr<SeNodeBase >();
}

// finds every named model in the effect's scene and hides it
void WeaponIconAnim::DisableModels()
{
	if (m_pEffect == 0)
	{
		return;
	}
	SeGraphNode* const root = m_pEffect->m_pRoot;
	if (root == 0)
	{
		return;
	}
	for (unsigned int i = 0; i < kNumIconModels; ++i)
	{
		const char* const name = g_WeaponIconModelNames[i];
		if (name == 0)
		{
			continue;
		}
		const SePtr<SeGraphNode > found(root->FindNodeByName(name).Get());
		if (found.Get() != 0)
		{
			m_models[i] = SePtr<SeNodeBase >(found);
			SeNodeBase* const model = m_models[i].Get();
			model->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
		}
	}
}

// The icon model of a weapon type.
SePtr<SeNodeBase > WeaponIconAnim::GetModelForWeapon(unsigned int weapon) const
{
	if (weapon < kNumWeaponTypes)
	{
		return SePtr<SeNodeBase >(GetModel(g_WeaponIconAnim_ModelForWeapon[weapon]).Get());
	}
	return SePtr<SeNodeBase >();
}

// hides the model shown, then shows the weapon's and plays the icon's on and idle animations;
// whether it plays
int WeaponIconAnim::Play(WeaponType weapon)
{
	int played = 0;
	const SePtr<SeNodeBase > current(GetModel(m_icon).Get());
	if (current.Get() != 0)
	{
		current->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
		SlDebugPrintfNoLevel("WeaponIconAnim::Play - disabling active model icon=%d, uid=%s\n", m_icon,
			g_WeaponIconModelNames[m_icon]);
	}
	m_icon = -1;
	DisableModels();
	if (weapon < kNumWeaponTypes)
	{
		const SePtr<SeNodeBase > model(GetModelForWeapon(weapon).Get());
		if (model.Get() != 0)
		{
			model->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
			m_icon = g_WeaponIconAnim_ModelForWeapon[weapon];
			if (m_pEffect != 0 && m_icon < static_cast<int>(kNumIconModels))
			{
				m_pEffect->PlayAnimation(0, false);
				m_pEffect->PlayAnimation(1, true);
				SlDebugPrintfNoLevel("WeaponIconAnim::Play - playing anim icon=%d, weapon=%s, uid=%s\n", m_icon,
					g_WeaponIconService_WeaponTypeNames[weapon], g_WeaponIconModelNames[m_icon]);
				played = 1;
			}
		}
	}
	return played;
}

void WeaponIconService::Activate(WeaponType weapon)
{
	const unsigned int type = static_cast<unsigned int>(weapon);
	if (m_pRacer == 0 || m_ready == 0 || (!m_pRacer->IsUnderAiControl() && m_pRacer->m_control != ::EControlType_Remote && EnableWeaponIconForLocalHuman == 0) || type >= kNumWeaponTypes || m_pAnim == 0)
	{
		return;
	}
	const int playing = m_pAnim->Play(weapon);
	m_playing = playing;
	if (playing == 0)
	{
		SlDebugPrintfNoLevel("Failed to play anim for weapon %s. (Check WeaponIconTable: does weapon type have an anim?)\n", g_WeaponIconService_WeaponTypeNames[type]);
	}
}

// the icon effect: the weapon icons scene with its on / idle / off animations, at the origin under
// the scene root, started; then no icon shown
void WeaponIconAnim::Create(Racer* racer)
{
	m_pRacer = racer;
	if (m_pEffect == 0)
	{
		m_pEffect = new (0x10) GameEffectAnimation();
		if (m_pEffect != 0)
		{
			m_pEffect->Instance(g_SeEntityWeaponIconsModelHash, 0);
			m_pEffect->AddAnimation(g_WeaponiconOnAnimHash_5, 0);
			m_pEffect->AddAnimation(g_WeaponiconIdleAnimHash_5, 1);
			m_pEffect->AddAnimation(g_WeaponiconOffAnimHash_3, 0);
			SeInstanceTransformNode* const root = m_pEffect->m_pRoot;
			if (root != 0)
			{
				root->SignalDirty();
				root->m_bLocalChanged = 1;
				SlSimdMath::CopyMatrix(root->m_local, g_SlMatrix4_Identity);
				const SePtr<SeGraphNode > node(m_pEffect->m_pRoot);
				const SePtr<SeNodeBase > sceneRoot = SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode();
				static_cast<SeGraphNode*>(sceneRoot.Get())->AddChildTail(node);
			}
			RaceHandler::m_pWorld->m_pEffectsManager->AddGameEffect(m_pEffect);
			m_pEffect->Start(0.0f);
			m_pEffect->m_options = GameEffectAnimation::kOption_KeepAlive;
		}
	}
	Reset();
}

WeaponIconService::WeaponIconService()
{
	m_pRacer = 0;
	m_ready = 0;
	m_pAnim = 0;
	m_playing = 0;
}

// the icon animation made once (for the service's racer), then reset
void WeaponIconService::InitialiseService()
{
	if (m_ready == 0)
	{
		m_pAnim = new (0x10) WeaponIconAnim();
		if (m_pAnim != 0)
		{
			m_pAnim->Create(m_pRacer);
		}
		m_ready = 1;
	}
	if (m_pAnim != 0)
	{
		m_pAnim->Reset();
	}
	m_playing = 0;
}

void WeaponIconService::OnMsg(Message*)
{
}

void WeaponIconService::UpdateService(float)
{
}

void WeaponIconService::Render()
{
}

// 0x00609E50 folded on PC with RacerAudio::SetServiceObject
void WeaponIconService::SetServiceObject(void* object)
{
	m_pRacer = static_cast<Racer*>(object);
}
