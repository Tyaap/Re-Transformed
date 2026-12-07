#include "Libraries/Race/Source/RacingGame/Race_GameTypeBase.h"
#include "Libraries/Race/Source/TrafficManager.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomManager.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "CarManager.h"
#include "DriverManager.h"
#include "Libraries/Race/Source/RacingGame/GameEffectsManager.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "Libraries/Water/Common/WaterManager.h"
#include "World.h"
#include "TrackManager.h"
#include "Libraries/Race/Source/RacingGame/CameraManager.h"
#include "WeaponManager.h"
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "HUDManager.h"
#include "MiniMapManager.h"
#include "AnimationManager.h"
#include "TrackSideObjects.h"
#include "SlPhysics/Common/Shared/SlPhysicsArray.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
#include "Libraries/WeaponPodManager/Common/Source/WeaponPodManager.h"
#include "Libraries/Race/Source/RacingGame/JumboMapInstance.h"
#include "RaceNetworkManager.h"
#include "SeCore/Common/SeClockManager.h"
#include "TickerMessage.h"
#include "Libraries/Race/Source/RacingGame/CarSkidMarks.h"
#include "GameConfig.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlPhysics/Common/Shared/SlPhysicsManager.inl"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class SeInstanceViewportOverlayNode;

// The physics manager's listener array, which the constructor adds the world to, out of line here.

template void SlCoreArray<SlPhysicsListener*>::Reserve(unsigned int);
template void SlCoreArray<SlPhysicsListener*>::Append(SlPhysicsListener*);

// the cars told the game stopped, then the HUD taken down
void World::StopGame()
{
	m_pCarManager->StopGame();
	m_pHUDManager->Destroy();
}
// The race world: its managers (cars, drivers, track, cameras, an object reset with the world, effects,
// weapons, HUD, audio, mini map, traffic). The updates forward to them; the water manager
// also runs before integration.
// The managers are read through the generated fields.

void World::PreUpdate(float dt)
{
	m_pCarManager->PreUpdate(dt);
}

// Update: the managers in order - track, cars, the track after the cars, drivers (DriverManager::Update and OnPreIntegrate),
// cameras, the managers (with the time) and the managers
// (both empty on PC, left out here), weapons, effects, the HUD, audio and the mini map.

void World::Update(float dt)
{
	m_pTrackManager->Update(dt);
	m_pCarManager->Update(dt);
	m_pTrackManager->PostCarUpdate(dt);
	m_pDriverManager->OnPreIntegrate(dt);
	m_pCameraManager->Update(dt);
	m_pTrackSideObjectManager->Update(dt);
	m_pAnimationManager->Update();
	m_pWeaponManager->Update(dt);
	m_pEffectsManager->Update(dt);
	m_pHUDManager->Update(dt);
	m_pAudioManager->Update(dt);
	m_pMiniMapManager->Update(dt);
}

void World::PostUpdate(float dt)
{
	m_pCarManager->PostUpdate(dt);
}

void World::SynchronisedUpdate()
{
	m_pCarManager->SynchronisedUpdate();
	m_pDriverManager->SynchronisedUpdate();
}

void World::OnPreIntegrate(float dt)
{
	WaterManager::ms_pSE_RTTI_SINGLETON->OnPreIntergrate(dt);
	m_pCarManager->OnPreIntegrate(dt);
	m_pDriverManager->OnPreIntegrate(dt);
}

void World::OnPostIntegrate(float dt)
{
	m_pCarManager->OnPostIntegrate(dt);
	m_pDriverManager->OnPostIntegrate(dt);
	m_pCameraManager->OnPostIntegrate(dt);
	m_pEffectsManager->OnPostIntegrate(dt);
	m_pWeaponManager->OnPostIntegrate(dt);
	m_pAudioManager->OnPostIntegrate(dt);
	static_cast<TriggerPhantomManager*>(TriggerPhantomManager::ms_pSE_RTTI_SINGLETON)->OnPostIntegrate(dt);
	if (RaceHandler::m_pGameType != 0)
	{
		RaceHandler::m_pGameType->OnPostIntegrate(dt);
	}
	if (RaceHandler::m_pGameSecondaryType != 0)
	{
		RaceHandler::m_pGameSecondaryType->OnPostIntegrate(dt);
	}
	if (m_pTrafficManager != 0)
	{
		m_pTrafficManager->OnPostIntegrate(dt);
	}
}

void World::OnPostUpdate()
{
	m_pEffectsManager->OnPostUpdate();
}

void World::OnReset()
{
	if (m_pGraphNode.Get() != 0)
	{
		m_pGraphNode->OnReset();
	}
}

SePtr<SeInstanceViewportOverlayNode> HUD::HUDManager::GetOverlayNode() const
{
	return m_overlayNode;
}

World::~World()
{
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->RemoveListener(this);
	WeaponPodManager::ms_pSE_RTTI_SINGLETON->ClearParticleClones();
	TriggerPhantomManager::ms_pSE_RTTI_SINGLETON->ClearParticleClones();
	delete m_pMiniMapManager;
	delete m_pWeaponManager;
	delete m_pTrackSideObjectManager;
	delete m_pAudioManager;
	delete m_pCameraManager;
	delete m_pDriverManager;
	delete m_pCarManager;
	delete m_pAnimationManager;
	delete m_pTrackManager;
	delete m_pHUDManager;
	delete m_pEffectsManager;
	m_pGraphNode->RemoveFromGraph(1);
	m_pGraphNode = static_cast<SeGraphNode*>(0);
	m_pTrafficManager = 0;
	if (Network_IsNetworkGame())
	{
		Network_RefreshManagerSession();
	}
	if (m_pJumboMap != 0)
	{
		m_pJumboMap->OnWorldEnd();
	}
	if (RaceNetworkManager::ms_pSE_RTTI_SINGLETON != 0)
	{
		RaceNetworkManager::ms_pSE_RTTI_SINGLETON->DestroyActiveDialogs();
		RaceNetworkManager::ms_pSE_RTTI_SINGLETON->DestroyInGameNetManagers();
	}
	RaceHandler::m_TickerManager.Clear();
	SeClockManager::ms_pSE_RTTI_SINGLETON->m_noSync = 1;
}

SePtr<SeInstanceViewportOverlayNode> World::GetViewportOverlayNodeInstance()
{
	return SePtr<SeInstanceViewportOverlayNode>(m_pHUDManager->GetOverlayNode().Get());
}

World::World()
{
	unsigned int humans = RaceHandler::GetNumLocalHumanRacers();
	if (g_GameConfig.m_splitScreenRender != 0)
	{
		humans = 4;
	}
	m_pCarManager = new CarManager(this);
	m_pDriverManager = new DriverManager(this);
	m_pTrackManager = new TrackManager(this);
	m_pCameraManager = new CameraManager();
	m_pGraphNode = new CarSkidMarks(humans > 2);
	m_pTrackSideObjectManager = new TrackSideObjectManager();
	m_pAnimationManager = new AnimationManager();
	m_pEffectsManager = new GameEffectsManager();
	m_pWeaponManager = new (0x10) WeaponManager();
	m_pHUDManager = new HUD::HUDManager();
	m_pAudioManager = new (0x10) GameAudioManager();
	m_pMiniMapManager = new (0x10) MiniMap::MiniMapManager();
	m_pTrafficManager = 0;
	m_pJumboMap = 0;
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_listeners.Append(this);
	if (Network_IsNetworkGame())
	{
		Network_InitGame();
	}
	if (RaceNetworkManager::ms_pSE_RTTI_SINGLETON != 0)
	{
		RaceNetworkManager::ms_pSE_RTTI_SINGLETON->CreateInGameNetManagers();
	}
	RaceHandler::m_TickerManager.Clear();
}
