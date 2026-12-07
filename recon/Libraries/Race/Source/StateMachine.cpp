#include "SeCore/Common/SeClockManager.h"
#include "StateBase.h"

#include "StateMachine.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/MemAllocNew.h"

#include "Libraries/Race/Source/RacingGame/AIWeaponsManager.h"

#include <new>
#include <string.h>
#include "GameState_ShowCountdown.h"

#include "Libraries/Race/Source/Frontend/MenuInterfaceForwarders.h"
#include "GameState_ShowResultsPartyPlay.h"

#include "Libraries/Race/Source/GameStateShowRewardEarned.h"

#include "ResourceList.h"
#include "Libraries/Race/Source/GameManager.h"
#include "Libraries/Race/Source/BehaviourAIBoatArena.h"
#include "Libraries/Race/Source/RacingGame/BehaviourAIBoatBase.h"
#include "Libraries/Race/Source/RacingGame/BehaviourAIBoatTrack.h"
#include "BehaviourAIBoatTrackLowLod.h"
#include "Libraries/Race/Source/RacingGame/BehaviourAICarArena.h"
#include "Libraries/Race/Source/RacingGame/BehaviourAICarBase.h"
#include "Libraries/Race/Source/RacingGame/BehaviourAICarTrack.h"
#include "BehaviourAICarTrackLowLod.h"
#include "BehaviourAIPlaneArena.h"
#include "BehaviourAIPlaneBase.h"
#include "Libraries/Race/Source/RacingGame/BehaviourAIPlaneNights.h"
#include "Libraries/Race/Source/RacingGame/BehaviourAIPlanePanza.h"
#include "Libraries/Race/Source/RacingGame/BehaviourAIPlaneTrack.h"
#include "BehaviourAIPlaneTrackLowLod.h"
#include "BehaviourAIVersusBoat.h"

#include "BehaviourAIVersusCar.h"

#include "BehaviourAIVersusPlane.h"

#include "BehaviourDisabled.h"
#include "BehaviourGrid.h"
#include "Libraries/Race/Source/RacingGame/BehaviourHuman.h"
#include "BehaviourRemote.h"
#include "BehaviourRespot.h"
#include "BehaviourRollingStart.h"
#include "BehaviourRollingStartBoat.h"
#include "BehaviourRollingStartPlane.h"
#include "Libraries/Race/Source/RacingGame/CameoBehaviourAnimatedHazard.h"
#include "Libraries/Race/Source/CameoAttackerFollowTrack.h"
#include "Libraries/Race/Source/CameoBehaviourStaticAttacker.h"
#include "Libraries/Race/Source/RacingGame/CameoBehaviourDropper.h"
#include "CameoBehaviourDropperFollowTrack.h"
#include "Libraries/Race/Source/RacingGame/CameoBehaviourFlagman.h"
#include "CameoBehaviourStaticFidget.h"

#include "GameState_Idle.h"
#include "GameState_LoadGameData.h"

#include "Libraries/Race/Source/GameStatePlayGame.h"
#include "GameState_PostResults.h"
#include "GameState_PostResultsGrandPrix.h"
#include "GameState_PostResultsOnline.h"
#include "GameState_RestartRace.h"
#include "GameState_SaveGame.h"
#include "GameState_SetupGameData.h"
#include "GameState_ShowAwards.h"
#include "GameState_ShowGrid.h"
#include "GameState_ShowInstructions.h"
#include "GameState_ShowPodiumSequence.h"
#include "GameState_ShowResultsMatchMaking.h"
#include "GameState_ShowStandingsPartyPlay.h"

#include "GameState_SyncNetwork.h"
#include "Libraries/Race/Source/RacingGame/GameState_Viewer.h"
#include "AnimSequenceManager.h"
#include "SlCore/Common/SlDebug.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class Message;

// A stack of states: the active state, the state below each one is kept in it, the depth, flag bits (1 = a state callback
// is running, 4 = a goto is pending), the state requested by ReqGoto, the target of FlushToState / FlushXLevels, and the
// clock sampled at the start of OnUpdate. All machines are chained in a global list (its head is a global). A state's id
// and the machine that owns it; the owner object is the machine's owner.
// g_StateMachineHead, the k* offsets and the clock read are descriptive.

StateMachine* g_StateMachineHead;                // 0x00BD13F0

namespace
{
	// Guessed: the names.
	enum
	{
		kFlag_Callback = 1,
		kFlag_ReturnPending = 2,
		kFlag_GotoPending = 4,
		kFlag_GosubPending = 8,
		kFlag_FlushPending = 0x10,
		kFlag_FlushToDepth = 0x20,
		kFlag_FlushLevels = 0x40
	};

	const unsigned int kMachine_NameLength = 0x1F;
}
StateBase::StateBase()
{
	m_id = StateID_None;
	m_below = 0;
	m_machine = 0;
}

char* StateBase::GetStateName(StateID id)
{
	switch (id)
	{
	case StateID_Idle:
		return "GameState_Idle";
	case StateID_LoadGameData:
		return "GameState_LoadGameData";
	case StateID_SetupGameData:
		return "GameState_SetupGameData";
	case StateID_ShowPreGameSequence:
		return "GameState_ShowPreGameSequence";
	case StateID_SyncNetwork:
		return "GameState_SyncNetwork";
	case StateID_ShowInstructions:
		return "GameState_ShowInstructions";
	case StateID_ShowGrid:
		return "GameState_ShowGrid";
	case StateID_ShowCountdown:
		return "GameState_ShowCountdown";
	case StateID_PlayGame:
		return "GameState_PlayGame";
	case StateID_Viewer:
		return "GameState_Viewer";
	case StateID_ManageRaceEnd:
		return "GameState_ManageRaceEnd";
	case StateID_ShowTopThree:
		return "GameState_ShowTopThree";
	case StateID_ShowPodiumSequence:
		return "GameState_ShowPodiumSequence";
	case StateID_ShowRewardEarned:
		return "GameState_ShowRewardEarned";
	case StateID_ShowAwards:
		return "GameState_ShowAwards";
	case StateID_ShowResultsGrandPrix:
		return "GameState_ShowResultsGrandPrix";
	case StateID_ShowResultsMatchMaking:
		return "GameState_ShowResultsMatchMaking";
	case StateID_ShowResultsPartyPlay:
		return "GameState_ShowResultsPartyPlay";
	case StateID_ShowResultsSingleRace:
		return "GameState_ShowResultsSingleRace";
	case StateID_ShowResultsTimeAttack:
		return "GameState_ShowResultsTimeAttack";
	case StateID_ShowStandingsPartyPlay:
		return "GameState_ShowStandingsPartyPlay";
	case StateID_ShowStandingsGrandPrix:
		return "GameState_ShowStandingsGrandPrix";
	case StateID_ShowFinalOptionsMenu:
		return "GameState_ShowFinalOptionsMenu";
	case StateID_ShowSelectDifficulty:
		return "GameState_ShowSelectDifficulty";
	case StateID_PostResults:
		return "GameState_PostResults";
	case StateID_PostResultsGrandPrix:
		return "GameState_PostResultsGrandPrix";
	case StateID_PostResultsOnline:
		return "GameState_PostResultsOnline";
	case StateID_SaveGame:
		return "GameState_SaveGame";
	case StateID_RestartRace:
		return "GameState_RestartRace";
	case StateID_BehaviourGrid:
		return "BehaviourGrid";
	case StateID_BehaviourHuman:
		return "BehaviourHuman";
	case StateID_BehaviourAICarBase:
		return "BehaviourAICarBase";
	case StateID_BehaviourAICarTrack:
		return "BehaviourAICarTrack";
	case StateID_BehaviourAICarTrackLowLod:
		return "BehaviourAICarTrackLowLod";
	case StateID_BehaviourAICarArena:
		return "BehaviourAICarArena";
	case StateID_BehaviourAIBoatBase:
		return "BehaviourAIBoatBase";
	case StateID_BehaviourAIBoatTrackLowLod:
		return "BehaviourAIBoatTrackLowLod";
	case StateID_BehaviourAIBoatTrack:
		return "BehaviourAIBoatTrack";
	case StateID_BehaviourAIBoatArena:
		return "BehaviourAIBoatArena";
	case StateID_BehaviourAIPlaneBase:
		return "BehaviourAIPlaneBase";
	case StateID_BehaviourAIPlaneTrackLowLod:
		return "BehaviourAIPlaneTrackLowLod";
	case StateID_BehaviourAIPlaneTrack:
		return "BehaviourAIPlaneTrack";
	case StateID_BehaviourAIPlaneArena:
		return "BehaviourAIPlaneArena";
	case StateID_BehaviourAIPlanePanza:
		return "BehaviourAIPlanePanza";
	case StateID_BehaviourAIPlaneNights:
		return "BehaviourAIPlaneNights";
	case StateID_BehaviourRespot:
		return "BehaviourRespot";
	case StateID_BehaviourRemote:
		return "BehaviourRemote";
	case StateID_BehaviourDisabled:
		return "BehaviourDisabled";
	case StateID_BehaviourAIVersusCar:
		return "BehaviourAIVersusCar";
	case StateID_BehaviourAIVersusCarStart:
		return "BehaviourAIVersusCarStart";
	case StateID_BehaviourAIVersusBoat:
		return "BehaviourAIVersusBoat";
	case StateID_BehaviourAIVersusBoatStart:
		return "BehaviourAIVersusBoatStart";
	case StateID_BehaviourAIVersusPlane:
		return "BehaviourAIVersusPlane";
	case StateID_BehaviourAIVersusPlaneStart:
		return "BehaviourAIVersusPlaneStart";
	case StateID_BehaviourRollingStart:
		return "BehaviourRollingStart";
	case StateID_BehaviourRollingStartBoat:
		return "BehaviourRollingStartBoat";
	case StateID_BehaviourRollingStartPlane:
		return "BehaviourRollingStartPlane";
	case StateID_CameoBehaviourStaticFidget:
		return "CameoBehaviourStaticFidget";
	case StateID_CameoBehaviourStaticFidgetFacePlayer:
		return "CameoBehaviourStaticFidgetFacePlayer";
	case StateID_CameoBehaviourAnimatedHazard:
		return "CameoBehaviourAnimatedHazard";
	case StateID_CameoBehaviourDropper:
		return "CameoBehaviourDropper";
	case StateID_CameoBehaviourDropperFollowTrack:
		return "CameoBehaviourDropperFollowTrack";
	case StateID_CameoBehaviourAttackerFollowTrack:
		return "CameoBehaviourAttackerFollowTrack";
	case StateID_CameoBehaviourAttackerStatic:
		return "CameoBehaviourAttackerStatic";
	case StateID_CameoBehaviourFlagman:
		return "CameoBehaviourFlagman";
	case StateID_WeaponBehaviourHomingRocket:
		return "WeaponBehaviourHomingRocket";
	case StateID_WeaponBehaviourNonHomingRocket:
		return "WeaponBehaviourNonHomingRocket";
	case StateID_WeaponBehaviourShield:
		return "WeaponBehaviourShield";
	case StateID_WeaponBehaviourMine:
		return "WeaponBehaviourMine";
	case StateID_WeaponBehaviourBoost:
		return "WeaponBehaviourBoost";
	case StateID_WeaponBehaviourUFO:
		return "WeaponBehaviourUFO";
	case StateID_WeaponBehaviourBlast:
		return "WeaponBehaviourBlast";
	case StateID_WeaponBehaviourFlippyMissile:
		return "WeaponBehaviourFlippyMissile";
	case StateID_WeaponBehaviourBees:
		return "WeaponBehaviourBees";
	case StateID_WeaponBehaviourAllStar:
		return "WeaponBehaviourAllStar";
	case StateID_WeaponBehaviourFirework:
		return "WeaponBehaviourFirework";
	default:
		return "NO STATE NAME AVAILABLE";
	}
}

void StateBase::OnMsg(Message*)
{
}

void StateBase::OnEnter()
{
}

void StateBase::OnExit()
{
}

void StateBase::OnRender()
{
}

void StateBase::OnUpdate()
{
}

void* StateBase::GetOwnerObject() const
{
	return m_machine->m_pOwnerObject;
}

StateMachine::StateMachine()
{
	m_name[0] = 0;
	m_depth = 0;
	m_pOwnerObject = 0;
	m_pCurrent = 0;
	m_flags = 0;
	m_unknown34 = 0;
	m_pPending = 0;
	m_flushToState = StateID_None;
	m_flushLevels = 0;
	m_pNext = g_StateMachineHead;
	m_updateTime = 0;
	g_StateMachineHead = this;
}

void StateMachine::SetName(const char* name)
{
	strncpy(m_name, name, kMachine_NameLength);
	m_name[kMachine_NameLength] = 0;
}

void StateMachine::OnSynchronisedUpdate()
{
	m_flags = m_flags | kFlag_Callback;
	if (m_pCurrent != 0)
	{
		m_pCurrent->OnSynchronisedUpdate();
	}
	m_flags = m_flags & ~kFlag_Callback;
}

void StateMachine::OnRender()
{
	m_flags = m_flags | kFlag_Callback;
	if (m_pCurrent != 0)
	{
		m_pCurrent->OnRender();
	}
	m_flags = m_flags & ~kFlag_Callback;
}

StateBase* StateMachine::FindState(StateID id) const
{
	StateBase* state = m_pCurrent;
	while (state != 0)
	{
		if (state->m_id == id)
		{
			return state;
		}
		state = state->m_below;
	}
	return 0;
}

void StateMachine::FlushXLevels(unsigned int levels)
{
	m_flags = m_flags | kFlag_Callback;
	m_flushLevels = levels;
	while (m_pCurrent != 0 && m_flushLevels != 0)
	{
		m_pCurrent->OnExit();
		StateBase* const below = m_pCurrent->m_below;
		delete m_pCurrent;
		m_depth = m_depth - 1;
		m_flushLevels = m_flushLevels - 1;
		m_pCurrent = below;
	}
	m_flags = m_flags & 0xFFFFFFA0;
	delete m_pPending;
	m_pPending = 0;
}

void StateMachine::FlushToDepth(unsigned int depth)
{
	m_flags = m_flags | kFlag_Callback;
	m_flushLevels = depth;
	while (m_pCurrent != 0 && static_cast<unsigned int>(m_depth) > depth)
	{
		m_pCurrent->OnExit();
		StateBase* const below = m_pCurrent->m_below;
		delete m_pCurrent;
		m_depth = m_depth - 1;
		m_pCurrent = below;
	}
	m_flags = m_flags & 0xFFFFFFC0;
	m_flushLevels = 0;
	delete m_pPending;
	m_pPending = 0;
}

void StateMachine::FlushToState(StateID id)
{
	m_flags = m_flags | kFlag_Callback;
	m_flushToState = id;
	while (m_pCurrent != 0 && m_pCurrent->m_id != m_flushToState)
	{
		m_pCurrent->OnExit();
		StateBase* const below = m_pCurrent->m_below;
		delete m_pCurrent;
		m_depth = m_depth - 1;
		m_pCurrent = below;
	}
	m_flags = m_flags & 0xFFFFFFE0;
	m_flushToState = StateID_None;
	delete m_pPending;
	m_pPending = 0;
}

void StateMachine::Flush()
{
	m_flags = m_flags | kFlag_Callback;
	while (m_pCurrent != 0)
	{
		m_pCurrent->OnExit();
		StateBase* const below = m_pCurrent->m_below;
		delete m_pCurrent;
		m_depth = m_depth - 1;
		m_pCurrent = below;
	}
	m_flags = m_flags & 0xFFFFFFE0;
	delete m_pPending;
	m_pPending = 0;
}

// Applies the requested changes until none is left: a flush (to a depth, by a number of levels,
// to a state or all the way) ends the processing; a return pops the active state (it exits and
// is deleted; the one below gets OnReturn); a goto replaces the active state with the pending one
// and a gosub pushes the pending one over it (the active one gets OnGosub); the new state enters.
// State callbacks run with flag 1 set.
void StateMachine::ProcessStateChanges()
{
	for (;;)
	{
		const unsigned int flags = m_flags;
		const unsigned int returning = (flags & 2) != 0;
		if (returning == 0 && (flags & (kFlag_GotoPending | kFlag_GosubPending | kFlag_FlushPending)) == 0)
		{
			return;
		}
		if ((flags & kFlag_FlushPending) != 0)
		{
			if ((flags & kFlag_FlushToDepth) != 0)
			{
				FlushToDepth(m_flushLevels);
				return;
			}
			if ((flags & kFlag_FlushLevels) != 0)
			{
				FlushXLevels(m_flushLevels);
				return;
			}
			if (m_flushToState == StateID_None)
			{
				Flush();
				return;
			}
			FlushToState(m_flushToState);
			return;
		}
		if (returning != 0)
		{
			m_flags = flags | kFlag_Callback;
			m_pCurrent->OnExit();
			StateBase* const removed = m_pCurrent;
			m_flags &= ~kFlag_Callback;
			StateBase* const below = removed->m_below;
			if (removed != 0)
			{
				delete removed;
			}
			m_flags &= ~kFlag_ReturnPending;
			m_depth = m_depth - 1;
			m_pCurrent = below;
			if (below != 0)
			{
				m_flags |= kFlag_Callback;
				below->OnReturn();
				m_flags &= ~kFlag_Callback;
			}
			continue;
		}
		if ((flags & kFlag_GotoPending) != 0)
		{
			if (m_pCurrent != 0)
			{
				m_flags = flags | kFlag_Callback;
				m_pCurrent->OnExit();
				StateBase* const removed = m_pCurrent;
				m_flags &= ~kFlag_Callback;
				StateBase* const below = removed->m_below;
				if (removed != 0)
				{
					delete removed;
				}
				m_depth = m_depth - 1;
				m_pCurrent = below;
			}
			m_pPending->m_below = m_pCurrent;
			m_depth = m_depth + 1;
			m_flags &= ~kFlag_GotoPending;
		}
		else if ((flags & kFlag_GosubPending) != 0)
		{
			if (m_pCurrent != 0)
			{
				m_flags = flags | kFlag_Callback;
				m_pCurrent->OnGosub();
				m_flags &= ~kFlag_Callback;
			}
			m_pPending->m_below = m_pCurrent;
			m_depth = m_depth + 1;
			m_flags &= ~kFlag_GosubPending;
		}
		else
		{
			continue;
		}
		StateBase* const entering = m_pPending;
		m_pCurrent = entering;
		m_pPending = 0;
		entering->OnEnter();
	}
}

StateMachine::~StateMachine()
{
	Flush();

	StateMachine* machine = g_StateMachineHead;
	if (machine == this)
	{
		g_StateMachineHead = m_pNext;
	}
	else
	{
		StateMachine* previous;
		do
		{
			previous = machine;
			if (previous == 0)
			{
				break;
			}
			machine = previous->m_pNext;
		} while (previous->m_pNext != this);
		previous->m_pNext = m_pNext;
	}
}

void StateMachine::OnUpdate()
{
	m_updateTime = SeClockManager::ms_pSE_RTTI_SINGLETON->m_updateTicks;
	ProcessStateChanges();
	if (m_pCurrent != 0)
	{
		m_pCurrent->OnUpdate();
	}
	ProcessStateChanges();
}

void StateMachine::OnMsg(Message* message)
{
	if (m_pCurrent != 0)
	{
		m_pCurrent->OnMsg(message);
		ProcessStateChanges();
	}
}

int StateBase::ProcessMachineStateChanges()
{
	StateMachine* const machine = m_machine;
	machine->ProcessStateChanges();
	machine->m_flags |= kFlag_ReturnPending;
	return reinterpret_cast<int>(machine->m_pCurrent->m_below);
}

// Create: the state object of a state id (16 byte aligned from the global allocator), given its id and machine; an unknown id or a failed
// allocation is reported on the debug output with the clock time and the state name. The simplest states have no constructor of their own
// (the state base and their vtable, with a few cleared words, set up here).
// Second pass: the three game state constructors matched until
// ITouchMenu / IMouseMenu got inline virtual destructors (2026-10-22).
// The StateTimer members are zeroed by their constructor.
void* StateBase::Create(StateID id, StateMachine* machine)
{
	StateBase* state = 0;
	switch (id)
	{
	case StateID_Idle:
		state = new (kMemAlloc, 0x10) GameState_Idle();
		break;
	case StateID_LoadGameData:
		state = new (kMemAlloc, 0x10) GameState_LoadGameData();
		break;
	case StateID_SetupGameData:
		state = new (kMemAlloc, 0x10) GameState_SetupGameData();
		break;
	case StateID_ShowPreGameSequence:
		state = new (kMemAlloc, 0x10) GameState_ShowPreGameSequence();
		break;
	case StateID_SyncNetwork:
		state = new (kMemAlloc, 0x10) GameState_SyncNetwork();
		break;
	case StateID_ShowInstructions:
		state = new (kMemAlloc, 0x10) GameState_ShowInstructions();
		break;
	case StateID_ShowGrid:
		state = new (kMemAlloc, 0x10) GameState_ShowGrid();
		break;
	case StateID_ShowCountdown:
		state = new (kMemAlloc, 0x10) GameState_ShowCountdown();
		break;
	case StateID_PlayGame:
		state = new (kMemAlloc, 0x10) GameState_PlayGame();
		break;
	case StateID_Viewer:
		state = new (kMemAlloc, 0x10) GameState_Viewer();
		break;
	case StateID_ManageRaceEnd:
		state = new (kMemAlloc, 0x10) GameState_ManageRaceEnd();
		break;
	case StateID_ShowTopThree:
		state = new (kMemAlloc, 0x10) GameState_ShowTopThree();
		break;
	case StateID_ShowPodiumSequence:
		state = new (kMemAlloc, 0x10) GameState_ShowPodiumSequence();
		break;
	case StateID_ShowRewardEarned:
		state = new (kMemAlloc, 0x10) GameState_ShowRewardEarned();
		break;
	case StateID_ShowAwards:
		state = new (kMemAlloc, 0x10) GameState_ShowAwards();
		break;
	case StateID_ShowResultsGrandPrix:
		state = new (kMemAlloc, 0x10) GameState_ShowResultsGrandPrix();
		break;
	case StateID_ShowResultsMatchMaking:
		state = new (kMemAlloc, 0x10) GameState_ShowResultsMatchMaking();
		break;
	case StateID_ShowResultsPartyPlay:
		state = new (kMemAlloc, 0x10) GameState_ShowResultsPartyPlay();
		break;
	case StateID_ShowResultsSingleRace:
		state = new (kMemAlloc, 0x10) GameState_ShowResultsSingleRace();
		break;
	case StateID_ShowResultsTimeAttack:
		state = new (kMemAlloc, 0x10) GameState_ShowResultsTimeAttack();
		break;
	case StateID_ShowStandingsPartyPlay:
		state = new (kMemAlloc, 0x10) GameState_ShowStandingsPartyPlay();
		break;
	case StateID_ShowStandingsGrandPrix:
		state = new (kMemAlloc, 0x10) GameState_ShowStandingsGrandPrix();
		break;
	case StateID_ShowFinalOptionsMenu:
		state = new (kMemAlloc, 0x10) GameState_ShowFinalOptionsMenu();
		break;
	case StateID_ShowSelectDifficulty:
		state = new (kMemAlloc, 0x10) GameState_ShowSelectDifficulty();
		break;
	case StateID_PostResults:
		state = new (kMemAlloc, 0x10) GameState_PostResults();
		break;
	case StateID_PostResultsGrandPrix:
		state = new (kMemAlloc, 0x10) GameState_PostResultsGrandPrix();
		break;
	case StateID_PostResultsOnline:
		state = new (kMemAlloc, 0x10) GameState_PostResultsOnline();
		break;
	case StateID_SaveGame:
		state = new (kMemAlloc, 0x10) GameState_SaveGame();
		break;
	case StateID_RestartRace:
		state = new (kMemAlloc, 0x10) GameState_RestartRace();
		break;
	case StateID_BehaviourGrid:
		state = new (kMemAlloc, 0x10) BehaviourGrid();
		break;
	case StateID_BehaviourHuman:
		state = new (kMemAlloc, 0x10) BehaviourHuman();
		break;
	case StateID_BehaviourAICarBase:
		state = new (kMemAlloc, 0x10) BehaviourAICarBase();
		break;
	case StateID_BehaviourAICarTrack:
		state = new (kMemAlloc, 0x10) BehaviourAICarTrack();
		break;
	case StateID_BehaviourAICarTrackLowLod:
		state = new (kMemAlloc, 0x10) BehaviourAICarTrackLowLod();
		break;
	case StateID_BehaviourAICarArena:
		state = new (kMemAlloc, 0x10) BehaviourAICarArena();
		break;
	case StateID_BehaviourAIBoatBase:
		state = new (kMemAlloc, 0x10) BehaviourAIBoatBase();
		break;
	case StateID_BehaviourAIBoatTrackLowLod:
		state = new (kMemAlloc, 0x10) BehaviourAIBoatTrackLowLod();
		break;
	case StateID_BehaviourAIBoatTrack:
		state = new (kMemAlloc, 0x10) BehaviourAIBoatTrack();
		break;
	case StateID_BehaviourAIBoatArena:
		state = new (kMemAlloc, 0x10) BehaviourAIBoatArena();
		break;
	case StateID_BehaviourAIPlaneBase:
		state = new (kMemAlloc, 0x10) BehaviourAIPlaneBase();
		break;
	case StateID_BehaviourAIPlaneTrackLowLod:
		state = new (kMemAlloc, 0x10) BehaviourAIPlaneTrackLowLod();
		break;
	case StateID_BehaviourAIPlaneTrack:
		state = new (kMemAlloc, 0x10) BehaviourAIPlaneTrack();
		break;
	case StateID_BehaviourAIPlaneArena:
		state = new (kMemAlloc, 0x10) BehaviourAIPlaneArena();
		break;
	case StateID_BehaviourAIPlanePanza:
		state = new (kMemAlloc, 0x10) BehaviourAIPlanePanza();
		break;
	case StateID_BehaviourAIPlaneNights:
		state = new (kMemAlloc, 0x10) BehaviourAIPlaneNights();
		break;
	case StateID_BehaviourRespot:
		state = new (kMemAlloc, 0x10) BehaviourRespot();
		break;
	case StateID_BehaviourRemote:
		state = new (kMemAlloc, 0x10) BehaviourRemote();
		break;
	case StateID_BehaviourDisabled:
		state = new (kMemAlloc, 0x10) BehaviourDisabled();
		break;
	case StateID_BehaviourAIVersusCar:
		state = new (kMemAlloc, 0x10) BehaviourAIVersusCar();
		break;
	case StateID_BehaviourAIVersusCarStart:
		state = new (kMemAlloc, 0x10) BehaviourAIVersusCarStart();
		break;
	case StateID_BehaviourAIVersusBoat:
		state = new (kMemAlloc, 0x10) BehaviourAIVersusBoat();
		break;
	case StateID_BehaviourAIVersusBoatStart:
		state = new (kMemAlloc, 0x10) BehaviourAIVersusBoatStart();
		break;
	case StateID_BehaviourAIVersusPlane:
		state = new (kMemAlloc, 0x10) BehaviourAIVersusPlane();
		break;
	case StateID_BehaviourAIVersusPlaneStart:
		state = new (kMemAlloc, 0x10) BehaviourAIVersusPlaneStart();
		break;
	case StateID_BehaviourRollingStart:
		state = new (kMemAlloc, 0x10) BehaviourRollingStart();
		break;
	case StateID_BehaviourRollingStartBoat:
		state = new (kMemAlloc, 0x10) BehaviourRollingStartBoat();
		break;
	case StateID_BehaviourRollingStartPlane:
		state = new (kMemAlloc, 0x10) BehaviourRollingStartPlane();
		break;
	case StateID_CameoBehaviourStaticFidget:
		state = new (kMemAlloc, 0x10) CameoBehaviourStaticFidget();
		break;
	case StateID_CameoBehaviourStaticFidgetFacePlayer:
		state = new (kMemAlloc, 0x10) CameoBehaviourStaticFidgetFacePlayer();
		break;
	case StateID_CameoBehaviourAnimatedHazard:
		state = new (kMemAlloc, 0x10) CameoBehaviourAnimatedHazard();
		break;
	case StateID_CameoBehaviourDropper:
		state = new (kMemAlloc, 0x10) CameoBehaviourDropper();
		break;
	case StateID_CameoBehaviourDropperFollowTrack:
		state = new (kMemAlloc, 0x10) CameoBehaviourDropperFollowTrack();
		break;
	case StateID_CameoBehaviourAttackerFollowTrack:
		state = new (kMemAlloc, 0x10) CameoBehaviourAttackerFollowTrack();
		break;
	case StateID_CameoBehaviourAttackerStatic:
		state = new (kMemAlloc, 0x10) CameoBehaviourAttackerStatic();
		break;
	case StateID_CameoBehaviourFlagman:
		state = new (kMemAlloc, 0x10) CameoBehaviourFlagman();
		break;
	case StateID_WeaponBehaviourHomingRocket:
		state = new (kMemAlloc, 0x10) WeaponBehaviourHomingRocket();
		break;
	case StateID_WeaponBehaviourNonHomingRocket:
		state = new (kMemAlloc, 0x10) WeaponBehaviourNonHomingRocket();
		break;
	case StateID_WeaponBehaviourShield:
		state = new (kMemAlloc, 0x10) WeaponBehaviourShield();
		break;
	case StateID_WeaponBehaviourMine:
		state = new (kMemAlloc, 0x10) WeaponBehaviourMine();
		break;
	case StateID_WeaponBehaviourBoost:
		state = new (kMemAlloc, 0x10) WeaponBehaviourBoost();
		break;
	case StateID_WeaponBehaviourUFO:
		state = new (kMemAlloc, 0x10) WeaponBehaviourUFO();
		break;
	case StateID_WeaponBehaviourBlast:
		state = new (kMemAlloc, 0x10) WeaponBehaviourBlast();
		break;
	case StateID_WeaponBehaviourFlippyMissile:
		state = new (kMemAlloc, 0x10) WeaponBehaviourFlippyMissile();
		break;
	case StateID_WeaponBehaviourBees:
		state = new (kMemAlloc, 0x10) WeaponBehaviourBees();
		break;
	case StateID_WeaponBehaviourAllStar:
		state = new (kMemAlloc, 0x10) WeaponBehaviourAllStar();
		break;
	case StateID_WeaponBehaviourFirework:
		state = new (kMemAlloc, 0x10) WeaponBehaviourFirework();
		break;
	default:
		SlDebugPrintfNoLevel("[t:%u] StateBase::Create() - Unknown state ID %d - %s\n", SeClockManager::ms_pSE_RTTI_SINGLETON->m_updateTicks, static_cast<int>(id), GetStateName(id));
		return 0;
	}
	if (state == 0)
	{
		SlDebugPrintfNoLevel("[t:%u] StateBase::Create() - Failed to create state %s\n", SeClockManager::ms_pSE_RTTI_SINGLETON->m_updateTicks, GetStateName(id));
		return 0;
	}
	state->m_machine = machine;
	state->m_id = id;
	return state;
}

// returns the new pending state (callers fill in its parameters)
StateBase* StateMachine::ReqGoto(StateID id)
{
	ProcessStateChanges();
	m_flags = m_flags | kFlag_GotoPending;
	return m_pPending = static_cast<StateBase*>(StateBase::Create(id, this));
}

// a change of state: the machine's pending changes done first, then a change marked (flag 4)
// and the new state made
void StateBase::Goto(StateID state)
{
	SlDebugPrintfNoLevel("GOING TO STATE:%d\n", state);
	StateMachine* const machine = m_machine;
	machine->ProcessStateChanges();
	machine->m_flags |= 4;
	machine->m_pPending = static_cast<StateBase*>(StateBase::Create(state, machine));
}
