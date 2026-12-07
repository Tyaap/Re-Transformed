#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "Libraries/Race/Source/GameManager.h"
#include "PickupBehaviour_AllStarMedal.h"
#include "Libraries/Race/Source/RacingGame/WeaponPodMagnet.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "Libraries/Race/Source/ServiceList.h"
#include "Libraries/Race/Source/User.h"
#include "Libraries/Race/Source/UserManager.h"
#include "Libraries/Race/Source/Frontend/cASNProfile.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"

#include "Libraries/Race/Source/RacingGame/stFrontEndExposedGlobals.inl"
#include "Libraries/Race/Source/ServiceHash.h"
#include "Libraries/Race/Source/RaceNetworkManager.h"
#include "Libraries/Race/Source/RacingGame/GameStringHashes.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	const char kIdleAnimName[] = "se_anim_stream_pickup_star|idle01";
	const char kHitAnimName[] = "se_anim_stream_pickup_star|hit01";
	const char kHighlightParticleName[] = "SeDefinitionParticleSystem_CoinLight_01";    // 0x00AB01C8
}

char* PickupBehaviour_AllStarMedal::GetIdleAnimName() const
{
	return const_cast<char*>(kIdleAnimName);
}

char* PickupBehaviour_AllStarMedal::GetHitAnimName() const
{
	return const_cast<char*>(kHitAnimName);
}

void PickupBehaviour_AllStarMedal::OnCollision(Racer&, unsigned int, unsigned int& result0, unsigned int& result1)
{
	result0 = 0;
	result1 = 0;
}

void PickupBehaviour_AllStarMedal::OnCollect(Racer& racer, unsigned int, unsigned int, unsigned int)
{
	TriggerPickupEffect(racer, GameEffectHash_Node_StarsExplode_AI);
	racer.HandleScoringMessage(HASH_Score_AllStarMedal, 0, 1);

	if (g_ASNProfile == 0)
	{
		return;
	}

	const int control = racer.m_control;
	if (control == EControlType_AI || control == EControlType_RemoteAI || control == EControlType_Remote)
	{
		return;
	}

	::User* const user = racer.m_pUser;
	if (user == 0)
	{
		return;
	}

	UserManager* const userManager = GameManager::ms_pSE_RTTI_SINGLETON->m_pUserManager;
	if (user != userManager->GetOrAddUser(cFrontEndManager::m_MasterPlayerDevice))
	{
		return;
	}

	if (&g_ASNProfile->m_saveData == 0)
	{
		return;
	}

	++racer.m_pRacerStats->m_medalsCollected;

	const unsigned int medals = racer.m_experience + 1;
	const unsigned int maxMedals = ::stFrontEndExposedGlobals::GetInstance()->m_maxCoinsEarnedPerRace;
	racer.m_experience = medals < maxMedals ? medals : maxMedals;
}

void PickupBehaviour_AllStarMedal::SetMagnetDone(Racer& racer)
{
	::PickupMagnet* const magnet = static_cast<::PickupMagnet*>(
		racer.m_services.GetService(ServiceHash_ALLSTARCOINMAGNET));
	if (magnet != 0)
	{
		magnet->SetDone();
	}
}

namespace
{
	// the highlight particle's name hash.
	// Guessed: the name.
	unsigned int HighlightParticleHash()
	{
		unsigned int hash = kFnvOffsetBasis;
		for (unsigned int i = 0; i < sizeof(kHighlightParticleName) - 1; ++i)
		{
			hash = (hash * kFnvPrime) ^ kHighlightParticleName[i];
		}
		return hash;
	}
}

unsigned int PickupBehaviour_AllStarMedal::GetHighlightParticleHash()
{
	return HighlightParticleHash();
}
