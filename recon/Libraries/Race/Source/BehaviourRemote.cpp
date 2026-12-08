#include "BehaviourRemote.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Racer.h"
#include "RacerNetworkService.h"
#include "Libraries/Race/Source/RacingGame/WeaponLauncherManager.h"
#include "WeaponManager.h"
#include "World.h"
#include "VehicleAudioTweaks.h"

BehaviourRemote::BehaviourRemote()
{
}

// A remote racer takes its controls from the network instead of a pad or the AI.
void BehaviourRemote::UpdateControls()
{
	RacerNetworkService* const networkService = m_pRacer->GetNetworkService();
	if (networkService != 0)
	{
		networkService->UpdateControls();
	}

	RaceHandler::m_pWorld->m_pWeaponManager->m_launchers.UpdateRemoteLauncher(m_pRacer);
}

// 0x00830FB0 folded on PC with BehaviourDisabled::OnEnter
void BehaviourRemote::OnEnter()
{
	BehaviourBase::OnEnter();
}

// 0x0083A100 folded on PC with BehaviourAIBoatBase::OnUpdate
void BehaviourRemote::OnUpdate()
{
	BehaviourBase::OnUpdate();
}
