#include "Libraries/Race/Source/RacingGame/GameEffectsManager.h"
#include "CameraManager.h"
#include "Libraries/Race/Source/GameEffect.h"
#include "RaceHandler.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "Track.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/World.h"
#include "GameEffectsManager.inl"
#include "Libraries/Race/Source/GameEventTypeHashes.h"
#include "TrackHashes.h"
#include "Libraries/Race/Source/Racer.h"

#include "SeCore/Common/SeApp.h"
#include "Libraries/Race/Source/GameInfo.h"
#include "GameEffectParticleSystem.h"
#include "SlMemory/Common/SlMemory.h"
#include <new>

#include "SeCore/Common/SePtr.h"
#include "SlCore/Common/SlStringT.h"
#include "Libraries/Race/Source/GameEffectScreenFade.h"

#include "Libraries/Race/Source/GameEffectScreenPortal.h"
#include "Libraries/Race/Source/GameEffectScreenSplash.h"

#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "Libraries/Race/Source/PartyManager.h"
#include "SeSceneGraph/Common/SeScene.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "Libraries/Race/Source/RacingGame/GameEffectVapourTrail.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include <map>
#include "Libraries/Race/Source/WeaponFx.h"
#include "WeaponFxClasses.h"
#include "Libraries/Race/Source/GameConfig.h"

#include "Libraries/Race/Source/GameModeInformation.h"
#include "SlCore/Common/SlDebug.h"
#include "Libraries/Race/Source/RacingGame/GenHashTable_GameEffectHashes.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class SeInstanceCameraNode;

namespace
{
	const int kMaxCars = 10;

	const unsigned int kPoolSize = 0x400;

	// a particle system asked for by the weapon effects: its name, and the pool size the assets ask
	// for (-1: none); the copy leaves the rest of the name's 0x20-byte slot alone
	struct EffectPoolRequest
	{
		SlStringT<char> m_name;
		int m_poolSize;

		// kept: the map's value type (a type, not a helper)
		explicit EffectPoolRequest(const SlStringT<char>& name) : m_name(name), m_poolSize(-1)
		{
		}

		EffectPoolRequest(const EffectPoolRequest& other) : m_name(other.m_name), m_poolSize(other.m_poolSize)
		{
		}
	};

	typedef std::map<unsigned int, EffectPoolRequest> EffectPoolRequests;

	const int kDefaultPoolSize = 6;
	const int kMaxPoolSize = 16;
}

extern "C" __declspec(dllimport) int __stdcall IsDebuggerPresent(void);

// AddToPool: the effect into the first free pool slot; false when the pool is full.
bool GameEffectsManager::AddToPool(GenHashTable_GameEffectHashes hash, GameEffect* effect)
{
	for (unsigned int i = 0; i < kPoolSize; ++i)
	{
		if (m_pool[i].m_hash == GameEffectPoolEntry::kFreeHash)
		{
			m_pool[i].m_hash = static_cast<unsigned int>(hash);
			m_pool[i].m_pEffect = effect;
			return true;
		}
	}
	return false;
}

GameEffect* GameEffectsManager::GetFreeFromPool(GenHashTable_GameEffectHashes type)
{
	float least = 1000.0f;
	int best = -1;
	for (unsigned int i = 0; i < kPoolSize; ++i)
	{
		if (m_pool[i].m_hash != static_cast<unsigned int>(type) || m_pool[i].m_pEffect == 0)
		{
			continue;
		}
		if (!m_pool[i].m_pEffect->m_isActive)
		{
			return m_pool[i].m_pEffect;
		}
		if (m_pool[i].m_pEffect->m_duration <= least)
		{
			least = m_pool[i].m_pEffect->m_duration;
			best = static_cast<int>(i);
		}
	}
	if (best >= 0)
	{
		return m_pool[best].m_pEffect;
	}
	return 0;
}

int FindViewPortCam(const SeInstanceCameraNode* camera)
{
	if (RaceHandler::m_pWorld == 0)
	{
		return 0;
	}
	return RaceHandler::m_pWorld->m_pCameraManager->IsAttachedToViewport(camera);
}

void GameEffectsManager::ResetScreenSplashes()
{
	for (unsigned int i = 0; i < m_screenSplashCount; ++i)
	{
		if (m_screenSplashes[i].Get() != 0)
		{
			m_screenSplashes[i]->OnReset();
		}
	}
}

// TriggerScreenSplash: with screen effects on the racer's viewport has its own
// screen splash; it is triggered when forced or when the boat is not grounded.

void GameEffectsManager::TriggerScreenSplash(Racer* racer, bool force, bool big)
{
	if (SeApp::ms_pSingleton->m_settings.m_screenSplashes == 0)
	{
		return;
	}
	const int view = static_cast<int>(racer->m_view);
	if (view < 0 || view >= static_cast<int>(m_screenSplashCount))
	{
		return;
	}
	if (m_screenSplashes[view].Get() != 0 && (force || racer->TestBoatGrounded(5.0f) == 0))
	{
		m_screenSplashes[view].Get()->Trigger(big);
	}
}

void GameEffectsManager::ResetScreenPortalEffects()
{
	for (unsigned int i = 0; i < m_screenPortalCount; ++i)
	{
		if (m_screenPortals[i].Get() != 0)
		{
			m_screenPortals[i]->OnReset();
		}
	}
}

// the racer's viewport portal value (the slot is checked against the count, not the last index)
void GameEffectsManager::SetScreenPortalValue(Racer* racer, float value)
{
	if (racer == 0)
	{
		return;
	}
	const int slot = static_cast<int>(racer->m_view);
	if (slot < 0 || slot > static_cast<int>(m_screenPortalCount))
	{
		return;
	}
	ScreenPortalSgNode* const portal = m_screenPortals[slot].Get();
	if (portal != 0)
	{
		portal->m_params.m_alpha = value;
	}
}

// IsMultiViewPort: more than one of the ten car slots holds a racer that is not in control state
// 7, 8 or 9 (the cars the race does not show in a viewport of their own).
bool IsMultiViewPort()
{
	if (RaceHandler::m_pWorld == 0)
	{
		return false;
	}
	unsigned int shown = 0;
	for (int slot = 0; slot < kMaxCars; ++slot)
	{
		const Racer* const racer = RaceHandler::GetCar(slot);
		if (racer != 0 && racer->m_control != EControlType_AI && racer->m_control != EControlType_RemoteAI &&
			racer->m_control != EControlType_Remote)
		{
			++shown;
		}
	}
	return shown > 1;
}

// CreateScreenSplashes / CreateScreenPortalEffect / CreateScreenFade: once the effects node
// exists, an instance of the screen splash manager's splash, portal or fade
// definition per viewport, named "ScreenSplashInstace_%i" / "ScreenPortalInstace_%i" (sic) /
// "ScreenFadeInstance_%d" and told its viewport; the splash definition loads its textures when it
// has none (single viewport only), the portal definition when its texture slot is empty.

void GameEffectsManager::CreateScreenSplashes(unsigned int viewports)
{
	if (viewports != 1 || m_effectsNode.Get() == 0 || ScreenSplashManager::ms_pSE_RTTI_SINGLETON->m_splashDefinition.Get() == 0)
	{
		return;
	}
	ScreenSplashDefNode* const definition = ScreenSplashManager::ms_pSE_RTTI_SINGLETON->m_splashDefinition.Get();
	while (m_screenSplashCount < viewports)
	{
		SlStringT<char> name;
		name.Sprintf("ScreenSplashInstace_%i", m_screenSplashCount);
		m_screenSplashes[m_screenSplashCount] =
			SePtr<ScreenSplashSgNode>(definition->Instance(name.AsChar(), m_effectsNode.Get(), 1));
		m_screenSplashes[m_screenSplashCount]->SetViewPort(m_screenSplashCount);
		++m_screenSplashCount;
	}
	if (m_screenSplashCount != 0 && definition != 0 && definition->HasTextures() == 0)
	{
		definition->InitialiseTextures(1);
	}
}

void GameEffectsManager::CreateScreenPortalEffect(unsigned int viewports)
{
	if (m_effectsNode.Get() == 0 || ScreenSplashManager::ms_pSE_RTTI_SINGLETON->m_portalDefinition.Get() == 0)
	{
		return;
	}
	ScreenPortalDefNode* const definition = ScreenSplashManager::ms_pSE_RTTI_SINGLETON->m_portalDefinition.Get();
	while (m_screenPortalCount < viewports)
	{
		SlStringT<char> name;
		name.Sprintf("ScreenPortalInstace_%i", m_screenPortalCount);
		m_screenPortals[m_screenPortalCount] =
			SePtr<ScreenPortalSgNode>(definition->Instance(name.AsChar(), m_effectsNode.Get(), 1));
		m_screenPortals[m_screenPortalCount]->SetViewPort(m_screenPortalCount);
		++m_screenPortalCount;
	}
	if (m_screenPortalCount != 0 && definition != 0 && definition->m_normalTexture.Get() == 0)
	{
		definition->InitialiseTextures(1);
	}
}

void GameEffectsManager::CreateScreenFade()
{
	if (m_screenFades[0].Get() != 0 || m_effectsNode.Get() == 0 || ScreenSplashManager::ms_pSE_RTTI_SINGLETON->m_fadeDefinition.Get() == 0)
	{
		return;
	}
	ASNDefinitionScreenFadeNode* const definition = ScreenSplashManager::ms_pSE_RTTI_SINGLETON->m_fadeDefinition.Get();
	for (int i = 0; i != 4; ++i)
	{
		SlStringT<char> name;
		name.Sprintf("ScreenFadeInstance_%d", i);
		const SePtr<SeInstanceNode> created = definition->Instance(name.AsChar(), m_effectsNode.Get(), 1);
		m_screenFades[i] = static_cast<ASNInstanceScreenFadeNode*>(created.Get());
		m_screenFades[i]->m_viewport = i;
	}
}

// on the render thread: the reference Cleanup took for it is dropped
void GameEffectsManager::CleanUpResources_Task(SlRenderContext&, void* declaration)
{
	SlResPtr<SlVertexDeclaration>::Release(static_cast<SlVertexDeclaration*>(declaration));
}

void GameEffectsManager::RemoveGameEffect(GameEffect* effect)
{
	if (effect != 0)
	{
		m_effects.remove(effect);
		m_limbo.remove(effect);
		effect->Destroy();
		delete effect;
	}
}

// The per frame passes over the active effects (after the physics and after the update, both
// skipping finished effects), removing an effect (from both lists, then destroyed and deleted)
// and resetting the screen splash and portal nodes.
void GameEffectsManager::OnPostIntegrate(float dt)
{
	for (std::list<GameEffect*>::iterator it = m_effects.begin(); it != m_effects.end();)
	{
		GameEffect* const effect = *it;
		++it;
		if (effect->m_finished == 0)
		{
			effect->OnPostIntegrate(dt);
		}
	}
}

void GameEffectsManager::OnPostUpdate()
{
	for (std::list<GameEffect*>::iterator it = m_effects.begin(); it != m_effects.end();)
	{
		GameEffect* const effect = *it;
		++it;
		if (effect->m_finished == 0)
		{
			effect->OnPostUpdate();
		}
	}
}

// The active effect at a position in the list (none past its end).
GameEffect* GameEffectsManager::GetEffectAt(unsigned int index)
{
	if (m_effects.size() > index)
	{
		unsigned int i = 0;
		for (std::list<GameEffect*>::iterator it = m_effects.begin(); it != m_effects.end(); ++it, ++i)
		{
			if (i == index)
			{
				return *it;
			}
		}
	}
	return 0;
}

GameEffectsManager::GameEffectsManager() : m_screenSplashCount(0), m_screenPortalCount(0)
{
	m_effectsCreated = 0;
	m_vapourTrailDefinition = static_cast<SeNodeBase*>(0);
	m_effects.clear();
	m_limbo.clear();
	for (unsigned int i = 0; i < kPoolSize; ++i)
	{
		m_pool[i].m_hash = GameEffectPoolEntry::kFreeHash;
	}
}

void GameEffectsManager::DestroyList(std::list<GameEffect*>& effects)
{
	for (std::list<GameEffect*>::iterator it = effects.begin(); it != effects.end();)
	{
		const std::list<GameEffect*>::iterator current = it++;
		GameEffect* const effect = *current;
		if (effect != 0)
		{
			effect->Destroy();
			delete effect;
			effects.erase(current);
		}
	}
}

void GameEffectsManager::ProcessLimboList(float dt)
{
	std::list<GameEffect*>::iterator it = m_limbo.begin();
	if (it == m_limbo.end())
	{
		return;
	}
	do
	{
		GameEffect* const effect = *it;
		if (effect->m_limboTime >= 0.1f)
		{
			effect->Destroy();
			delete effect;
			it = m_limbo.erase(it);
		}
		else
		{
			effect->m_limboTime = effect->m_limboTime + dt;
			++it;
		}
	} while (it != m_limbo.end());
}

// on the render thread: the effects' vertex declaration (a position, a colour and a texture
// coordinate)
void GameEffectsManager::CreateRenderResources_Task(SlRenderContext& context, void*)
{
	m_vertexDeclaration = SlVertexDeclaration_Create();
	SlVertexElement* const elements = m_vertexDeclaration->SetNumElements(context, 3);
	elements[0].Set(0, 0, SlVertexElementType_Float, 3, SlVertexElementUsage_Position);  // stream 0, offset 0x0: the position
	elements[1].Set(0, 0xC, SlVertexElementType_UByteN, 4, SlVertexElementUsage_Colour);  // offset 0xC: the colour
	elements[2].Set(0, 0x10, SlVertexElementType_Float, 2, SlVertexElementUsage_TexCoord);  // offset 0x10: the texture coordinate
	m_vertexDeclaration->Create(context);
}

void GameEffectsManager::Cleanup()
{
	while (m_screenSplashCount-- != 0)
	{
		if (m_screenSplashes[m_screenSplashCount].Get() != 0)
		{
			m_screenSplashes[m_screenSplashCount]->RemoveFromGraph(1);
			m_screenSplashes[m_screenSplashCount] = static_cast<ScreenSplashSgNode*>(0);
		}
	}
	while (m_screenPortalCount-- != 0)
	{
		if (m_screenPortals[m_screenPortalCount].Get() != 0)
		{
			m_screenPortals[m_screenPortalCount]->RemoveFromGraph(1);
			m_screenPortals[m_screenPortalCount] = static_cast<ScreenPortalSgNode*>(0);
		}
	}
	for (int i = 0; i < 4; ++i)
	{
		if (m_screenFades[i].Get() != 0)
		{
			m_screenFades[i]->RemoveFromGraph(1);
			m_screenFades[i] = static_cast<ASNInstanceScreenFadeNode*>(0);
		}
	}
	DestroyList(m_effects);
	DestroyList(m_limbo);
	for (unsigned int i = 0; i < kPoolSize; ++i)
	{
		m_pool[i].m_hash = GameEffectPoolEntry::kFreeHash;
	}
	m_vapourTrailDefinition = 0;
	// the render thread drops the declaration: it holds a reference of its own until then
	InterlockedIncrement(&m_vertexDeclaration->m_refCount);
	SlRenderer::AddRenderTask(this, &GameEffectsManager::CleanUpResources_Task, m_vertexDeclaration.Get(), 0);
	m_vertexDeclaration.Reset();
	ScreenSplashManager::ms_pSE_RTTI_SINGLETON->DeleteSplashObject();
	ScreenSplashManager::ms_pSE_RTTI_SINGLETON->DeleteFadeObject();
	ScreenSplashManager::ms_pSE_RTTI_SINGLETON->DeleteScreenPortalObject();
	if (m_effectsNode.Get() != 0)
	{
		m_effectsNode->RemoveFromGraph(1);
		m_effectsNode = 0;
	}
}

// AddGameEffect: the effect appended to the active list and told its manager. Update: every
// active effect updates unless finished; its life running out finishes it, its stop timer stops
// it and its reparent timer moves it under the effects node; finished effects move to the limbo
// list. ProcessLimboList: a limbo effect waits 0.1 s, then is destroyed, deleted and dropped.
void GameEffectsManager::AddGameEffect(GameEffect* effect)
{
	m_effects.push_front(effect);
	effect->m_pManager = this;
}

// InstanceParticleSystem: a new particle effect (0xE0 bytes from the global allocator, 16 byte
// aligned) instanced from the named definition, pooled under the hash (a full pool is logged and
// breaks into an attached debugger), appended to the active effects and told its manager.
GameEffectParticleSystem* GameEffectsManager::InstanceParticleSystem(const char* name, GenHashTable_GameEffectHashes hash)
{
	GameEffectParticleSystem* const effect = new (0x10) GameEffectParticleSystem();
	if (effect != 0)
	{
		effect->OnInstance(0, name, 0, 1);
		if (!AddToPool(hash, effect))
		{
			SlDebugPrintfNoLevel("Failed to add effect to pool. Consider increasing EFFECT_POOL_SIZE");
			if (IsDebuggerPresent() != 0)
			{
				__debugbreak();
			}
		}
		m_effects.push_back(effect);
		effect->m_pManager = this;
	}
	return effect;
}

// CreatePoolEntry: one pooled particle effect by its hash -- the particle system definition of
// that name instanced into the pool (InstanceParticleSystem); an unknown hash is logged and
// breaks into an attached debugger.
void GameEffectsManager::CreatePoolEntry(GenHashTable_GameEffectHashes hash)
{
	switch (hash)
	{
	case GameEffectHash_PufferBubbles_01:
		InstanceParticleSystem("System_PufferBubbles_01", GameEffectHash_PufferBubbles_01);
		return;
	case GameEffectHash_Snowman_Impact_01:
		InstanceParticleSystem("SeDefinitionParticleSystem_Snowman_Impact_01", GameEffectHash_Snowman_Impact_01);
		return;
	case GameEffectHash_BOMB_EXP:
		InstanceParticleSystem("EmDefVParticleSystem_BOMB_EXP", GameEffectHash_BOMB_EXP);
		return;
	case GameEffectHash_FireworkTRAIL_01:
		InstanceParticleSystem("SeDefinitionParticleSystem_FireworkTRAIL_01", GameEffectHash_FireworkTRAIL_01);
		return;
	case GameEffectHash_FlippyImpact_01:
		InstanceParticleSystem("SeDefinitionParticleSystem_FlippyImpact_01", GameEffectHash_FlippyImpact_01);
		return;
	case GameEffectHash_UFOCharge_01:
		InstanceParticleSystem("SeDefinitionParticleSystem_UFOCharge_01", GameEffectHash_UFOCharge_01);
		return;
	case GameEffectHash_Snowman_MuzzleFlash_01:
		InstanceParticleSystem("SeDefinitionParticleSystem_Snowman_MuzzleFlash_01", GameEffectHash_Snowman_MuzzleFlash_01);
		return;
	case GameEffectHash_SuperGloveMagic:
		InstanceParticleSystem("SeDefinitionParticleSystem_SuperGloveMagic", GameEffectHash_SuperGloveMagic);
		return;
	case GameEffectHash_TNT_Shockwave_AIR:
		InstanceParticleSystem("SeDefinitionParticleSystem_TNT_Shockwave_AIR", GameEffectHash_TNT_Shockwave_AIR);
		return;
	case GameEffectHash_SwarmHIT_01:
		InstanceParticleSystem("SeDefinitionParticleSystem_SwarmHIT_01", GameEffectHash_SwarmHIT_01);
		return;
	case GameEffectHash_GloveABSORB_01:
		InstanceParticleSystem("SeDefinitionParticleSystem_GloveABSORB_01", GameEffectHash_GloveABSORB_01);
		return;
	case GameEffectHash_CoinSpawn_01:
		InstanceParticleSystem("SeDefinitionParticleSystem_CoinSpawn_01", GameEffectHash_CoinSpawn_01);
		return;
	case GameEffectHash_LOCAL_HIT_01_FlySmall:
		InstanceParticleSystem("EmDefVParticleSystem_LOCAL_HIT_01_FlySmall", GameEffectHash_LOCAL_HIT_01_FlySmall);
		return;
	case GameEffectHash_WarpAppear_01:
		InstanceParticleSystem("SeDefinitionParticleSystem_WarpAppear_01", GameEffectHash_WarpAppear_01);
		return;
	case GameEffectHash_UFOCar_Status:
		InstanceParticleSystem("SeDefinitionParticleSystem_UFOCar_Status", GameEffectHash_UFOCar_Status);
		return;
	case GameEffectHash_RC_Transform:
		InstanceParticleSystem("SeDefinitionParticleSystem_RC_Transform", GameEffectHash_RC_Transform);
		return;
	case GameEffectHash_FIREWORK_EXPLOSION_01:
		InstanceParticleSystem("SeDefinitionParticleSystem_FIREWORK_EXPLOSION_01", GameEffectHash_FIREWORK_EXPLOSION_01);
		return;
	case GameEffectHash_SwarmON:
		InstanceParticleSystem("SeDefinitionParticleSystem_SwarmON", GameEffectHash_SwarmON);
		return;
	case GameEffectHash_TNT_Smoke:
		InstanceParticleSystem("SeDefinitionParticleSystem_TNT_Smoke", GameEffectHash_TNT_Smoke);
		return;
	case GameEffectHash_TNT_Shockwave_01:
		InstanceParticleSystem("SeDefinitionParticleSystem_TNT_Shockwave_01", GameEffectHash_TNT_Shockwave_01);
		return;
	case GameEffectHash_ChargeLaser_Attack_02:
		InstanceParticleSystem("SeDefinitionParticleSystem_ChargeLaser_Attack_02", GameEffectHash_ChargeLaser_Attack_02);
		return;
	case GameEffectHash_WarpGate_01:
		InstanceParticleSystem("SeDefinitionParticleSystem_WarpGate_01", GameEffectHash_WarpGate_01);
		return;
	case GameEffectHash_PufferPopForward_01:
		InstanceParticleSystem("System_PufferPopForward_01", GameEffectHash_PufferPopForward_01);
		return;
	case GameEffectHash_Node_StarsExplode_AI:
		InstanceParticleSystem("SeDefinitionParticleSystemNode_StarsExplode_AI", GameEffectHash_Node_StarsExplode_AI);
		return;
	case GameEffectHash_CLOCKPICKUP_01:
		InstanceParticleSystem("SeDefinitionParticleSystem_CLOCKPICKUP_01", GameEffectHash_CLOCKPICKUP_01);
		return;
	case GameEffectHash_PICKUP_01:
		InstanceParticleSystem("EmDefVParticleSystem_PICKUP_01", GameEffectHash_PICKUP_01);
		return;
	case GameEffectHash_Traffic_collision_effect_PS:
		InstanceParticleSystem("Traffic_collision_effect_PS", GameEffectHash_Traffic_collision_effect_PS);
		return;
	case GameEffectHash_MB_ScaleUp_01:
		InstanceParticleSystem("SeDefinitionParticleSystem_MB_ScaleUp_01", GameEffectHash_MB_ScaleUp_01);
		return;
	case GameEffectHash_ChargeLaser_Charge_01:
		InstanceParticleSystem("SeDefinitionParticleSystem_ChargeLaser_Charge_01", GameEffectHash_ChargeLaser_Charge_01);
		return;
	case GameEffectHash_MB_Squash_01:
		InstanceParticleSystem("SeDefinitionParticleSystem_MB_Squash_01", GameEffectHash_MB_Squash_01);
		return;
	case GameEffectHash_RC_SMOKE:
		InstanceParticleSystem("SeDefinitionParticleSystem_RC_SMOKE", GameEffectHash_RC_SMOKE);
		return;
	case GameEffectHash_FlippyDespawn_01:
		InstanceParticleSystem("SeDefinitionParticleSystem_FlippyDespawn_01", GameEffectHash_FlippyDespawn_01);
		return;
	case GameEffectHash_SwarmProjectile_01:
		InstanceParticleSystem("SeDefinitionParticleSystem_SwarmProjectile_01", GameEffectHash_SwarmProjectile_01);
		return;
	case GameEffectHash_GloveSHOCKWAVE_01:
		InstanceParticleSystem("SeDefinitionParticleSystem_GloveSHOCKWAVE_01", GameEffectHash_GloveSHOCKWAVE_01);
		return;
	case GameEffectHash_PufferTrail_01:
		InstanceParticleSystem("System_PufferTrail_01", GameEffectHash_PufferTrail_01);
		return;
	case GameEffectHash_PufferLaunch_01:
		InstanceParticleSystem("System_PufferLaunch_01", GameEffectHash_PufferLaunch_01);
		return;
	case GameEffectHash_SnowBallTrail_01:
		InstanceParticleSystem("SeDefinitionParticleSystem_SnowBallTrail_01", GameEffectHash_SnowBallTrail_01);
		return;
	case GameEffectHash_FinishConfetti_01:
		InstanceParticleSystem("SeDefinitionParticleSystem_FinishConfetti_01", GameEffectHash_FinishConfetti_01);
		return;
	case GameEffectHash_ChargeLaser_Attack_01:
		InstanceParticleSystem("SeDefinitionParticleSystem_ChargeLaser_Attack_01", GameEffectHash_ChargeLaser_Attack_01);
		return;
	case GameEffectHash_Node_AncientLaser:
		InstanceParticleSystem("SeDefinitionParticleSystemNode_AncientLaser", GameEffectHash_Node_AncientLaser);
		return;
	case GameEffectHash_Node_RC_BoatSpray:
		InstanceParticleSystem("SeDefinitionParticleSystemNode_RC_BoatSpray", GameEffectHash_Node_RC_BoatSpray);
		return;
	case GameEffectHash_SnowStatus_01:
		InstanceParticleSystem("SeDefinitionParticleSystem_SnowStatus_01", GameEffectHash_SnowStatus_01);
		return;
	case GameEffectHash_HotRod_Flame_01:
		InstanceParticleSystem("SeDefinitionParticleSystem_HotRod_Flame_01", GameEffectHash_HotRod_Flame_01);
		return;
	case GameEffectHash_TNT_Status_01:
		InstanceParticleSystem("SeDefinitionParticleSystem_TNT_Status_01", GameEffectHash_TNT_Status_01);
		return;
	case GameEffectHash_PufferPop_01:
		InstanceParticleSystem("System_PufferPop_01", GameEffectHash_PufferPop_01);
		return;
	case GameEffectHash_SnowmanAppear_01:
		InstanceParticleSystem("SeDefinitionParticleSystem_SnowmanAppear_01", GameEffectHash_SnowmanAppear_01);
		return;
	case GameEffectHash_SnowStatus_02:
		InstanceParticleSystem("SeDefinitionParticleSystem_SnowStatus_02", GameEffectHash_SnowStatus_02);
		return;
	case GameEffectHash_WarpBullet_01:
		InstanceParticleSystem("SeDefinitionParticleSystem_WarpBullet_01", GameEffectHash_WarpBullet_01);
		return;
	case GameEffectHash_HotRod_Explosion:
		InstanceParticleSystem("SeDefinitionParticleSystem_HotRod_Explosion", GameEffectHash_HotRod_Explosion);
		return;
	case GameEffectHash_Eliminated_01:
		InstanceParticleSystem("SeDefinitionParticleSystem_Eliminated_01", GameEffectHash_Eliminated_01);
		return;
	case GameEffectHash_OVERTAKE_IMPACT_01:
		InstanceParticleSystem("SeDefinitionParticleSystem_OVERTAKE_IMPACT_01", GameEffectHash_OVERTAKE_IMPACT_01);
		return;
	case GameEffectHash_UFOLight_01:
		InstanceParticleSystem("SeDefinitionParticleSystem_UFOLight_01", GameEffectHash_UFOLight_01);
		return;
	case GameEffectHash_FlippyStatus_01:
		InstanceParticleSystem("SeDefinitionParticleSystem_FlippyStatus_01", GameEffectHash_FlippyStatus_01);
		return;
	case GameEffectHash_Homing_Impact_01:
		InstanceParticleSystem("SeDefinitionParticleSystem_Homing_Impact_01", GameEffectHash_Homing_Impact_01);
		return;
	case GameEffectHash_SwarmTrail_01:
		InstanceParticleSystem("SeDefinitionParticleSystem_SwarmTrail_01", GameEffectHash_SwarmTrail_01);
		return;
	case GameEffectHash_PufferBlock_01:
		InstanceParticleSystem("System_PufferBlock_01", GameEffectHash_PufferBlock_01);
		return;
	case GameEffectHash_LOCAL_HIT_01:
		InstanceParticleSystem("EmDefVParticleSystem_LOCAL_HIT_01", GameEffectHash_LOCAL_HIT_01);
		return;
	case GameEffectHash_SwarmStatus_01:
		InstanceParticleSystem("SeDefinitionParticleSystem_SwarmStatus_01", GameEffectHash_SwarmStatus_01);
		return;
	case GameEffectHash_Node_RCCarSparks:
		InstanceParticleSystem("SeDefinitionParticleSystemNode_RCCarSparks", GameEffectHash_Node_RCCarSparks);
		return;
	case GameEffectHash_Fireball_01:
		InstanceParticleSystem("EmDefVParticleSystem_Fireball_01", GameEffectHash_Fireball_01);
		return;
	case GameEffectHash_MGun_MuzzleFlash_01:
		InstanceParticleSystem("SeDefinitionParticleSystem_MGun_MuzzleFlash_01", GameEffectHash_MGun_MuzzleFlash_01);
		return;
	case GameEffectHash_FlippySmoke_01:
		InstanceParticleSystem("SeDefinitionParticleSystem_FlippySmoke_01", GameEffectHash_FlippySmoke_01);
		return;
	case GameEffectHash_FirstHazardSmoke:
		InstanceParticleSystem("SeDefinitionParticleSystem_FirstHazardSmoke", GameEffectHash_FirstHazardSmoke);
		return;
	case GameEffectHash_CANCEL_01:
		InstanceParticleSystem("EmDefVParticleSystem_CANCEL_01", GameEffectHash_CANCEL_01);
		return;
	case GameEffectHash_SnowStatus_03:
		InstanceParticleSystem("SeDefinitionParticleSystem_SnowStatus_03", GameEffectHash_SnowStatus_03);
		return;
	case GameEffectHash_RC_Boost:
		InstanceParticleSystem("SeDefinitionParticleSystem_RC_Boost", GameEffectHash_RC_Boost);
		return;
	case GameEffectHash_RCSpawn:
		InstanceParticleSystem("SeDefinitionParticleSystem_RCSpawn", GameEffectHash_RCSpawn);
		return;
	default:
		break;
	}
	SlDebugPrintfNoLevel("Failed to create pool entry. Invalid game effect type");
	if (IsDebuggerPresent() != 0)
	{
		__debugbreak();
	}
}

GameEffectsManager::~GameEffectsManager()
{
	Cleanup();
}

void GameEffectsManager::Update(float dt)
{
	std::list<GameEffect*>::iterator it = m_effects.begin();
	if (it != m_effects.end())
	{
		do
		{
			GameEffect* const effect = *it;
			++it;
			int done = 1;
			if (effect->m_finished == 0)
			{
				done = effect->Update(dt);
			}
			if (effect->m_linger > 0.0f)
			{
				effect->m_linger -= dt;
				if (effect->m_linger < 0.0f)
				{
					effect->m_finished = 1;
				}
			}
			if (effect->m_duration > 0.0f)
			{
				effect->m_duration -= dt;
				if (effect->m_duration < 0.0f)
				{
					effect->Stop();
				}
			}
			if (effect->m_reparentTimer > 0.0f)
			{
				effect->m_reparentTimer -= dt;
				if (effect->m_reparentTimer < 0.0f && m_effectsNode.Get() != 0)
				{
					effect->Reparent(m_effectsNode.Get());
				}
			}
			if (done == 1)
			{
				m_effects.remove(effect);
				m_limbo.push_back(effect);
			}
		} while (it != m_effects.end());
	}
	ProcessLimboList(dt);
}

// AddEffectToPoolByName: as many such effects of one definition, the pool slot taken inline.
void GameEffectsManager::AddEffectToPoolByName(const char* name, GenHashTable_GameEffectHashes hash, unsigned int count)
{
	for (unsigned int n = 0; n < count; ++n)
	{
		GameEffectParticleSystem* const effect = new (0x10) GameEffectParticleSystem();
		if (effect != 0)
		{
			effect->OnInstance(0, name, 0, 1);
			unsigned int i = 0;
			for (; i < kPoolSize; ++i)
			{
				if (m_pool[i].m_hash == GameEffectPoolEntry::kFreeHash)
				{
					m_pool[i].m_hash = static_cast<unsigned int>(hash);
					m_pool[i].m_pEffect = effect;
					break;
				}
			}
			if (i == kPoolSize)
			{
				SlDebugPrintfNoLevel("Failed to add effect to pool. Consider increasing EFFECT_POOL_SIZE");
				if (IsDebuggerPresent() != 0)
				{
					__debugbreak();
				}
			}
			m_effects.push_back(effect);
			effect->m_pManager = this;
		}
	}
}

// CreateEffectsPool: while the pool is empty (its first slot is free) it is filled with that
// many instances of each pooled effect (AddEffectToPool is a loop of CreatePoolEntry); the game types HASH_Overtake and HASH_BillyHatcher and two tracks
// (HASH_classic_b, 0x1EF56CE1) add their own.
void GameEffectsManager::CreateEffectsPool()
{
	if (m_pool[0].m_hash != GameEffectPoolEntry::kFreeHash)
	{
		return;
	}
	struct Pool
	{
		static void Add(GameEffectsManager* manager, unsigned int hash, int count)
		{
			for (int i = count; i != 0; --i)
			{
				manager->CreatePoolEntry(static_cast<GenHashTable_GameEffectHashes>(hash));
			}
		}
	};
	Pool::Add(this, GameEffectHash_SwarmProjectile_01, 3);
	Pool::Add(this, GameEffectHash_SwarmTrail_01, 10);
	Pool::Add(this, GameEffectHash_SwarmON, 6);
	Pool::Add(this, GameEffectHash_SwarmHIT_01, 6);
	Pool::Add(this, GameEffectHash_SwarmStatus_01, 5);
	Pool::Add(this, GameEffectHash_PICKUP_01, 5);
	Pool::Add(this, GameEffectHash_Node_StarsExplode_AI, 8);
	Pool::Add(this, GameEffectHash_LOCAL_HIT_01, 5);
	Pool::Add(this, GameEffectHash_LOCAL_HIT_01_FlySmall, 5);
	Pool::Add(this, GameEffectHash_Snowman_Impact_01, 8);
	Pool::Add(this, GameEffectHash_SnowBallTrail_01, 8);
	Pool::Add(this, GameEffectHash_SnowStatus_01, 5);
	Pool::Add(this, GameEffectHash_SnowStatus_02, 5);
	Pool::Add(this, GameEffectHash_SnowStatus_03, 5);
	Pool::Add(this, GameEffectHash_Snowman_MuzzleFlash_01, 5);
	Pool::Add(this, GameEffectHash_Homing_Impact_01, 5);
	Pool::Add(this, GameEffectHash_Fireball_01, 5);
	Pool::Add(this, GameEffectHash_CANCEL_01, 5);
	Pool::Add(this, GameEffectHash_BOMB_EXP, 5);
	Pool::Add(this, GameEffectHash_TNT_Shockwave_01, 5);
	Pool::Add(this, GameEffectHash_TNT_Shockwave_AIR, 5);
	Pool::Add(this, GameEffectHash_TNT_Status_01, 5);
	Pool::Add(this, GameEffectHash_HotRod_Flame_01, 18);
	Pool::Add(this, GameEffectHash_HotRod_Explosion, 5);
	Pool::Add(this, GameEffectHash_Node_RCCarSparks, 5);
	Pool::Add(this, GameEffectHash_RC_SMOKE, 5);
	Pool::Add(this, GameEffectHash_RC_Transform, 5);
	Pool::Add(this, GameEffectHash_Node_RC_BoatSpray, 5);
	Pool::Add(this, GameEffectHash_PufferTrail_01, 5);
	Pool::Add(this, GameEffectHash_PufferPop_01, 5);
	Pool::Add(this, GameEffectHash_PufferPopForward_01, 5);
	Pool::Add(this, GameEffectHash_PufferBubbles_01, 5);
	Pool::Add(this, GameEffectHash_PufferLaunch_01, 5);
	Pool::Add(this, GameEffectHash_PufferBlock_01, 5);
	Pool::Add(this, GameEffectHash_GloveSHOCKWAVE_01, 5);
	Pool::Add(this, GameEffectHash_GloveABSORB_01, 5);
	Pool::Add(this, GameEffectHash_FlippySmoke_01, 5);
	Pool::Add(this, GameEffectHash_FlippyImpact_01, 5);
	Pool::Add(this, GameEffectHash_FlippyDespawn_01, 5);
	Pool::Add(this, GameEffectHash_FlippyStatus_01, 5);
	Pool::Add(this, GameEffectHash_FireworkTRAIL_01, 5);
	Pool::Add(this, GameEffectHash_FIREWORK_EXPLOSION_01, 5);
	Pool::Add(this, GameEffectHash_CoinSpawn_01, 5);
	Pool::Add(this, GameEffectHash_UFOCar_Status, 5);
	Pool::Add(this, GameEffectHash_UFOCharge_01, 5);
	Pool::Add(this, GameEffectHash_UFOLight_01, 5);
	Pool::Add(this, GameEffectHash_RCSpawn, 5);
	Pool::Add(this, GameEffectHash_RC_Boost, 5);
	Pool::Add(this, GameEffectHash_TNT_Smoke, 5);
	Pool::Add(this, GameEffectHash_SuperGloveMagic, 5);
	Pool::Add(this, GameEffectHash_Eliminated_01, 5);
	Pool::Add(this, GameEffectHash_FinishConfetti_01, 3);
	if (RaceHandler::m_pCurrentGame->m_mode == HASH_Overtake)
	{
		Pool::Add(this, GameEffectHash_CLOCKPICKUP_01, 5);
		Pool::Add(this, GameEffectHash_OVERTAKE_IMPACT_01, 5);
	}
	if (RaceHandler::m_pCurrentGame->m_mode == HASH_BillyHatcher)
	{
		CreatePoolEntry(GameEffectHash_MB_ScaleUp_01);
		Pool::Add(this, GameEffectHash_MB_Squash_01, 4);
	}
	const unsigned int track = RaceHandler::m_pTrack->m_pInfo->m_nameHash;
	if (track == HASH_classic_b || RaceHandler::m_pTrack->m_pInfo->m_nameHash == HASH_outrun)
	{
		Pool::Add(this, GameEffectHash_Traffic_collision_effect_PS, 5);
	}
}

// CreateEffects: the effects node (a transform node under the scene root) once, the render
// resources, the vapour trail definition once, the effect pool, the screen splash manager's
// splash (single player or a one-member party only), fade and portal definitions, and the fades.

void GameEffectsManager::CreateEffects()
{
	m_effectsCreated = 1;
	if (m_effectsNode.Get() == 0)
	{
		const SePtr<SeNodeBase> root(SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode().Get());
		m_effectsNode = SeCreateNode<SeInstanceTransformNode>();
		static_cast<SeGraphNode*>(root.Get())->AddChildTail(SePtr<SeGraphNode>(m_effectsNode.Get()));
	}
	SlRenderer::AddRenderTask(this, &GameEffectsManager::CreateRenderResources_Task, 0, 0);
	if (m_vapourTrailDefinition.Get() == 0)
	{
		m_vapourTrailDefinition = SeCreateNode<SeDefinitionNodeVapourTrail>();
	}
	CreateEffectsPool();
	if (!PartyManager::IsInitialised() || PartyManager::CountMemberNum() == 1)
	{
		ScreenSplashManager::ms_pSE_RTTI_SINGLETON->CreateSplashObject();
	}
	ScreenSplashManager::ms_pSE_RTTI_SINGLETON->CreateFadeObject();
	ScreenSplashManager::ms_pSE_RTTI_SINGLETON->CreateScreenPortalObject();
	CreateScreenFade();
}

// CreateEffectsFromDatabase: once the effects exist, the particle systems of the race's weapon
// effects get their pool entries. Every particle system asset of the racers' four weapon effect
// definitions is gathered by its name's hash (the pool sizes the assets ask for added up; -1 asks
// for none), then each is added to the pool by name: 6 entries when no size was asked for, at
// most 16. The map is a local std::map (its tree operations are the instantiations listed above).
void GameEffectsManager::CreateEffectsFromDatabase(const WeaponFx::WeaponFxDatabase& database)
{
	if (m_effectsCreated == 0)
	{
		return;
	}
	EffectPoolRequests requests;
	for (int racer = 0; racer < g_GameConfig.m_numCars; ++racer)
	{
		RacerInfo* const info = g_GameConfig.m_pRacerInfo[racer];
		if (info == 0)
		{
			continue;
		}
		for (int type = 0; type <WeaponFx::FxDefinitionType_None; ++type)
		{
			const WeaponFx::FxDefinitionGroup* const group =
				WeaponFx::GetDefinitionGroup(database, info->m_weaponFxDefs[type].GetHash());
			if (group == 0)
			{
				continue;
			}
			for (unsigned int i = 0; i < group->m_definitions.size(); ++i)
			{
				const std::vector<WeaponFx::FxAsset>& assets = group->m_definitions[i].m_assets;
				for (unsigned int j = 0; j < assets.size(); ++j)
				{
					const WeaponFx::FxAsset& asset = assets[j];
					if (asset.m_type != WeaponFx::AssetType_ParticleSystem)
					{
						continue;
					}
					const unsigned int name = const_cast<SlStringT<char> &>(asset.m_name).GetHash();
					const int poolSize = asset.m_poolSize;
					const EffectPoolRequests::iterator request =
						requests.insert(EffectPoolRequests::value_type(name, EffectPoolRequest(asset.m_name))).first;
					if (poolSize != -1)
					{
						if (request->second.m_poolSize == -1)
						{
							request->second.m_poolSize = 0;
						}
						request->second.m_poolSize += poolSize;
					}
				}
			}
		}
	}
	for (EffectPoolRequests::iterator request = requests.begin(); request != requests.end(); ++request)
	{
		int count = request->second.m_poolSize;
		if (count == -1)
		{
			count = kDefaultPoolSize;
		}
		else if (count >= kMaxPoolSize)
		{
			count = kMaxPoolSize;
		}
		AddEffectToPoolByName(request->second.m_name.AsChar(), static_cast<GenHashTable_GameEffectHashes>(request->first), count);
	}
}
