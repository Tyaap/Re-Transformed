#include "Libraries/Race/Source/RacingGame/Race_GameTypeBase.h"
#include "TrafficManager.h"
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
#include "SeCore/Common/SeTickRate.h"
#include "SlPhysics/Common/SlPhysicsManagerClass.h"
#include "Libraries/WeaponPodManager/Common/Source/WeaponPodManager.h"
#include "Libraries/Race/Source/RacingGame/JumboMapInstance.h"
#include "RaceNetworkManager.h"
#include "SeCore/Common/SeClockManager.h"
#include "TickerMessage.h"
#include "Libraries/Race/Source/RacingGame/CarSkidMarks.h"
#include "GameConfig.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlPhysics/Common/Shared/SlPhysicsManager.inl"
#include "NetworkFEHelpers.h"
#include "VehicleAudioTweaks.h"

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

void World::PreUpdate(float dt)
{
	m_pCarManager->PreUpdate(dt);
}

void RacerMarkers_FrameUpdate(float dt);  // RacerMarkerService.cpp

// Not in the original: the HUD is the drawing group's (SeTickRate::g_hudPerFrame). Its update runs at each display
// frame, by the time the frame shows (its clock moved on by the world updates' steps), after the racers' markers are
// placed over the cars as the frame draws them; a frame two or more world update steps on updates it in about that
// many steps. It stops with the world's updates.
namespace
{
	World* g_World_frameWorld = 0;
	SeTickRate::FrameClock g_World_hudClock;
	unsigned int g_World_hudUpdate = 0;  // SeTickRate::g_slowUpdates as the world's last update ran
}

static void World_FrameUpdate()
{
	World* const world = g_World_frameWorld;
	if (world == 0 || world->m_pHUDManager == 0 || SeTickRate::g_hudPerFrame == 0 || g_World_hudUpdate + 1 != SeTickRate::g_slowUpdates)
	{
		return;
	}
	const float dt = g_World_hudClock.Frame();
	RacerMarkers_FrameUpdate(dt);
	const float step = g_World_hudClock.m_step;
	// whole steps, to the nearest: a frame about a step long (its offset from the tick wobbles a little from frame to
	// frame) is one update, a frame two steps long (30 fps) two
	unsigned int steps = 1;
	if (step > 0.0f)
	{
		steps = static_cast<unsigned int>(dt / step + 0.5f);
		steps = steps < 1 ? 1 : (steps > 4 ? 4 : steps);
	}
	for (unsigned int i = 0; i < steps; ++i)
	{
		world->m_pHUDManager->Update(dt / static_cast<float>(steps));
		++SeTickRate::g_statHudUpdates;
	}
	++SeTickRate::g_statHudFrames;
}

// The managers update in this order: track, cars, the track after the cars, drivers, cameras, track side objects,
// animation, weapons, effects, the HUD, audio and the mini map.
//
// Not in the original: at every fast tick (SeTickRate.h: the whole update at the fast rate; RaceHandler::Update), dt
// the fast tick's, in the original's order. The cars, the track after them, the drivers, the track side objects and
// the animation update at each (the last four do nothing that counts ticks: they only point the frame at the track,
// or are empty); so do the track's own update (the visibility fades), the cameras, the weapons, the effects and the
// mini map (SeTickRate::kPart_World); the HUD and audio are held to the 60 Hz tick (SeTickRate::TickPart), their
// reasons given there.
void World::Update(float fastDt)
{
	{
		// the entities' visibility fades (SeTickRate::kPart_World): each update reads the previous one's alpha (the
		// other buffer) and times its fade on the clock's frame time, then hands its buffer to the render thread, which
		// moves the alpha on by the frame's offset from the newest tick (EntityVisibilityManager); a display frame
		// after several updates draws the newest
		SeTickRate::TickPart part(SeTickRate::kPart_World, fastDt);
		if (part.m_runs != 0)
		{
			m_pTrackManager->Update(part.m_dt);
		}
	}
	m_pCarManager->Update(fastDt);
	m_pTrackManager->PostCarUpdate(fastDt);
	m_pDriverManager->OnPreIntegrate(fastDt);
	// the cameras (racing, they update at each physics step: CameraManager::OnPostIntegrate; this only while the
	// physics is paused), their components converted for any step (SeTickRate::NForDt); the weapons' timers and
	// dropped coins, the effects' lifetimes and the particle systems they place, on dt with their per tick blends
	// converted (the particles step at the display frames: SeParticleManager_Frame; the machine gun's tracer test is
	// held: WeaponManager::Update); the mini map's camera, as the cameras
	SeTickRate::TickPart world(SeTickRate::kPart_World, fastDt);
	if (world.m_runs != 0)
	{
		m_pCameraManager->Update(world.m_dt);
	}
	m_pTrackSideObjectManager->Update(fastDt);
	m_pAnimationManager->Update();
	if (world.m_runs != 0)
	{
		m_pWeaponManager->Update(world.m_dt);
		m_pEffectsManager->Update(world.m_dt);
	}
	{
		SeTickRate::TickPart part(SeTickRate::kPart_Held, fastDt);
		if (part.m_runs != 0)
		{
			const float dt = part.m_dt;
			if (SeTickRate::g_hudPerFrame != 0)
			{
				// (the HUD at the display frames: World_FrameUpdate)
				if (g_World_frameWorld != this)
				{
					g_World_frameWorld = this;
					g_World_hudClock.Reset();
				}
				g_World_hudClock.Tick(dt);
				g_World_hudUpdate = SeTickRate::g_slowUpdates;
				SeApp_AddFrameUpdate(&World_FrameUpdate, 0);
			}
			else
			{
				m_pHUDManager->Update(dt);
			}
			// the vehicles' sounds go to Wwise in its frames (1024 samples, about 21 ms) and the engines' simulation
			// steps in whole milliseconds (RacerAudio.h)
			m_pAudioManager->Update(dt);
		}
	}
	if (world.m_runs != 0)
	{
		m_pMiniMapManager->Update(world.m_dt);
	}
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

void RacerCollisionListener_RestoreTickHits();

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
	// Not in the original: the tick groups at a fast rate (SeTickRate). The step work runs with every physics step (the
	// camera and the moving objects are recorded on each one for the display), its per-step constants converted; the
	// audio (the doppler: the distance one step moved over the clock's 60 Hz frame time) once a 60 Hz tick, a tick long.
	if (SeTickRate::IsBaseTick())
	{
		m_pAudioManager->OnPostIntegrate(dt * static_cast<float>(SeTickRate::TicksPerBaseTick()));
	}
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
	if (SeTickRate::IsBaseTick())
	{
		// the racers' strongest hits of the tick's steps, for the 60 Hz readers (a no-op at 60 Hz)
		RacerCollisionListener_RestoreTickHits();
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
	if (g_World_frameWorld == this)
	{
		g_World_frameWorld = 0;
	}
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
	m_pWeaponManager = new (16) WeaponManager();
	m_pHUDManager = new HUD::HUDManager();
	m_pAudioManager = new (16) GameAudioManager();
	m_pMiniMapManager = new (16) MiniMap::MiniMapManager();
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
