#include "Libraries/Race/Source/GameManager.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"

#include "Libraries/Race/Source/StickerFunctions.h"
#include "Libraries/Race/Source/RacingGame/Track.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "TrackManager.h"
#include "World.h"
#include "SlMemory/Common/SlMemory.h"
#include "SuMTRand.h"
#include "GrandPrixTournament.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeBase.h"
#include "GameConfig.h"
#include "Finisher.h"
#include <string.h>
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "User.h"
#include "Libraries/Race/Source/GameModeInformation.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/RacingGame/eFrontEndMode.h"
#include "Libraries/Race/Source/RacingGame/GameStringHashes.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// The results screen's "interesting stuff": for every sticker (the GameManager count of them) the human racer (control
// neither 7 nor 9) who was just awarded it with the highest value, as {sticker, racer, value} entries (0xC bytes each).
// With more than five, five are picked at random.
// Two things are reproduced as the code has them: the value a racer must beat is read from the work array at the
// sticker's index (not the number of entries found), and the random pick starts from -1, which matches the unused slots
// (-1) and so is taken at once; only the later picks draw random entries until one equals a slot already filled.

namespace
{
	const unsigned int kMaxShown = 5;
	const unsigned int kNone = 0xFFFFFFFF;

	typedef RewardInteresting Interesting;

	const int kDifficulty_Hardest = 3;
}

void RewardProcessing::AwardEndOfRaceStickers(Racer* racer, int place)
{
	if (racer == 0)
	{
		return;
	}
	if (racer->m_pUser != 0)
	{
		if (GameManager::ms_pSE_RTTI_SINGLETON->CountAwardedStickers(racer->m_pUser) >= GameManager::ms_pSE_RTTI_SINGLETON->GetStickerCriteria("System Master"))
		{
			GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(racer->m_pUser, "System Master", 1, 0);
		}
	}
	bool allRounds = false;
	if (GameManager::IsGameTournament() != 0 && GrandPrixTournament::m_CurrentRound == GrandPrixTournament::m_NumRounds &&
		RaceHandler::m_pGameType->Succeeded(-1) != 0)
	{
		allRounds = true;
		for (unsigned int round = 0; round < GrandPrixTournament::m_NumRounds; ++round)
		{
			if (static_cast<unsigned int>(GrandPrixTournament::GetRacerScore(static_cast<unsigned int>(racer->m_index), round)) < 10)
			{
				allRounds = false;
				break;
			}
		}
	}
	if (allRounds)
	{
		racer->HandleScoringMessage(HASH_Score_EndingGpSeriesleader, 0, 1);
		if (g_GameConfig.m_difficulty == kDifficulty_Hardest && racer->m_pUser != 0)
		{
			GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(racer->m_pUser, "Four in a row", 1, 0);
		}
	}

	if (GetEventType() == eEventType_SingleRace && place < RaceHandler::m_iNumActiveRacers - 1)
	{
		RacerStats* const stats = racer->m_pRacerStats;
		if (RaceHandler::GetFinishReason(racer->m_index) == 1)
		{
			const float finishTime = stats->m_finishTime;
			const int next = RaceHandler::m_FinalPositions[place + 1].m_racer;
			if (next != 0xFF)
			{
				Racer* const behind = RaceHandler::GetCar(next);
				if (behind != 0)
				{
					const float behindTime = behind->m_pRacerStats->m_finishTime;
					const double gap = behindTime - finishTime;
					const float limit = static_cast<float>(GameManager::ms_pSE_RTTI_SINGLETON->GetStickerCriteria("Magic Second") / 100.0);
					if (gap <= limit && racer->m_pUser != 0)
					{
						GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(racer->m_pUser, "Magic Second", 1, 0);
					}
				}
			}
		}
	}

	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* other = 0;
		if (RaceHandler::m_ppCar != 0 && i >= 0 && i < RaceHandler::m_iNumCarsInRace)
		{
			other = RaceHandler::m_ppCar[i];
		}
		if (other == 0 || !RaceHandler::GetIsFinished(other->m_index))
		{
			continue;
		}
		const int fired = other->m_pRacerStats->m_weaponsFired;
		if (fired <= 0)
		{
			continue;
		}
		const int hits = other->m_pRacerStats->m_weaponHits;
		if (hits <= 0)
		{
			continue;
		}
		float rate = static_cast<float>(hits) / fired;
		rate = rate * 100.0f;
		const double percent = rate;
		if (GameManager::ms_pSE_RTTI_SINGLETON->GetStickerCriteria("Lock On Sight") <= percent)
		{
			GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(other->m_pUser, "Lock On Sight", 1, 0);
		}
		if (Network_IsNetworkGame() && GetGameMode() == eGameMode_Online && percent < GameManager::ms_pSE_RTTI_SINGLETON->GetStickerCriteria("Klutz Cop"))
		{
			GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(other->m_pUser, "Klutz Cop", 1, 0);
		}
	}

	if (!Network_IsNetworkGame() || GetGameMode() != eGameMode_Online)
	{
		return;
	}
	const int margin = GameManager::ms_pSE_RTTI_SINGLETON->GetStickerCriteria("Gain Ground");
	const unsigned int ratingRaw = Network_LobbyGetRating(static_cast<unsigned int>(racer->m_index));
	const unsigned int rating = ratingRaw < 1000000000 ? ratingRaw / 100000 : ratingRaw / 1000000;
	const int position = RaceHandler::GetFinalPositionForRacer(racer->m_index);
	int fastest = -1;
	float bestLap = 99999.0f;
	int gained = 0;
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* other = 0;
		if (RaceHandler::m_ppCar != 0 && i >= 0 && i < RaceHandler::m_iNumCarsInRace)
		{
			other = RaceHandler::m_ppCar[i];
		}
		if (other == 0)
		{
			continue;
		}
		if (gained == 0 && other != racer)
		{
			const unsigned int otherRatingRaw = Network_LobbyGetRating(static_cast<unsigned int>(other->m_index));
			const unsigned int otherRating = otherRatingRaw < 1000000000 ? otherRatingRaw / 100000 : otherRatingRaw / 1000000;
			const int otherPosition = RaceHandler::GetFinalPositionForRacer(other->m_index);
			if (otherRating != 0 && rating != 0 && rating + margin <= otherRating && position >= 0 && otherPosition >= 0 &&
				position < otherPosition && racer->m_pUser != 0)
			{
				GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(racer->m_pUser, "Gain Ground", 1, 0);
				gained = 1;
			}
		}
		if (other->m_pRacerStats->m_bestLapTime < bestLap && other->m_pRacerStats->m_bestLapTime > 0.0f)
		{
			bestLap = other->m_pRacerStats->m_bestLapTime;
			fastest = i;
		}
	}
	if (fastest == -1)
	{
		return;
	}
	Racer* const winner = (RaceHandler::m_ppCar == 0 || fastest < 0 || fastest >= RaceHandler::m_iNumCarsInRace) ? 0 : RaceHandler::m_ppCar[fastest];
	if (winner->m_pUser != 0 && (GetEventType() == eEventType_SingleRace || GetEventType() == eEventType_BoostRace))
	{
		GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(RaceHandler::GetCar(fastest)->m_pUser,
			"Speed Shoes", 1, 0);
	}
}

void __stdcall RewardProcessing::RecordFinish(Racer* racer, int position)
{
	if (racer == 0)
	{
		return;
	}
	::User* const user = racer->m_pUser;
	if (user == 0)
	{
		return;
	}
	user->RecordFinishPosition(position, static_cast<unsigned char>(RaceHandler::m_iNumActiveRacers));
	racer->m_pRacerStats->GetFruitMachineChallengeSuccess();
}

void RewardProcessing::AwardRaceStickers(Racer* racer)
{
	if (racer == 0)
	{
		return;
	}
	const RacerInfo* const info = racer->m_pRacerInfo;
	if (info != 0)
	{
		SlStringT<char> sticker;
		const TrackInfo* const track = RaceHandler::m_pWorld->m_pTrackManager->m_pTrack->m_pInfo;
		if (track != 0)
		{
			if (info->m_hash == Hash("aiai"))
			{
				if (strcmp(track->m_pTrackEntity, "monkeyball") == 0)
				{
					sticker = "Monkey Target";
				}
			}
			else if (info->m_hash == Hash("amy"))
			{
				if (strcmp(track->m_pTrackEntity, "classic_a") == 0)
				{
					sticker = "Piko Power!";
				}
			}
			else if (info->m_hash == Hash("amigo"))
			{
				if (strcmp(track->m_pTrackEntity, "samba") == 0)
				{
					sticker = "Mambo De Amigo!";
				}
			}
			else if (info->m_hash == Hash("beat"))
			{
				if (strcmp(track->m_pTrackEntity, "jetsetradio") == 0)
				{
					sticker = "Funky Radio";
				}
			}
			else if (info->m_hash == Hash("gilius"))
			{
				if (strcmp(track->m_pTrackEntity, "goldenaxe") == 0)
				{
					sticker = "Return To Yuria";
				}
			}
			else if (info->m_hash == Hash("gum"))
			{
				if (strcmp(track->m_pTrackEntity, "classic_b") == 0)
				{
					sticker = "Humming The Bassline";
				}
			}
			else if (info->m_hash == Hash("knuckles"))
			{
				if (strcmp(track->m_pTrackEntity, "skysanctuary") == 0)
				{
					sticker = "Guardian Of Angel Island";
				}
			}
			else if (info->m_hash == Hash("meemee"))
			{
				if (strcmp(track->m_pTrackEntity, "monkeyball") == 0)
				{
					sticker = "Monkey Target";
				}
			}
			else if (info->m_hash == Hash("nights"))
			{
				if (strcmp(track->m_pTrackEntity, "nights") == 0)
				{
					sticker = "Dream Delight";
				}
			}
			else if (info->m_hash == Hash("reala"))
			{
				if (strcmp(track->m_pTrackEntity, "nights") == 0)
				{
					sticker = "Dream Delight";
				}
			}
			else if (info->m_hash == Hash("segabot"))
			{
				if (strcmp(track->m_pTrackEntity, "allstarfinale") == 0)
				{
					sticker = "To Be This Good";
				}
			}
			else if (info->m_hash == Hash("shadow"))
			{
				if (strcmp(track->m_pTrackEntity, "seasidehill2") == 0)
				{
					sticker = "Sonic Heroes";
				}
			}
			else if (info->m_hash == Hash("joemusashi"))
			{
				if (strcmp(track->m_pTrackEntity, "shinobi") == 0)
				{
					sticker = "Revenge Of Shinobi";
				}
			}
			else if (info->m_hash == Hash("sonic"))
			{
				if (strcmp(track->m_pTrackEntity, "seasidehill2") == 0)
				{
					sticker = "Sonic Heroes";
				}
			}
			else if (info->m_hash == Hash("tails"))
			{
				if (strcmp(track->m_pTrackEntity, "starlightcarnival") == 0)
				{
					sticker = "Miles Per Hour";
				}
			}
			else if (info->m_hash == Hash("vyse"))
			{
				if (strcmp(track->m_pTrackEntity, "skiesofarcadia") == 0)
				{
					sticker = "Pirate's Wrath";
				}
			}
			else if (info->m_hash == Hash("eggman"))
			{
				if (strcmp(track->m_pTrackEntity, "classic_c") == 0)
				{
					sticker = "Eggs-traordinary";
				}
			}
			if (sticker.m_uLength != 0 && racer->m_pUser != 0)
			{
				GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(racer->m_pUser, sticker.m_pData, 1, 0);
			}
		}
	}
	if (racer->m_hitByWeapon == 0 && GetEventType() == eEventType_SingleRace)
	{
		GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(racer->m_pUser, "Scud Racer", 1, 0);
	}
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_WorldTour && g_GameConfig.m_difficulty == 3 && racer->m_pUser != 0)
	{
		GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(racer->m_pUser, "Hardcore", 1, 0);
	}
	if (Network_IsNetworkGame() && racer->m_pUser != 0)
	{
		GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(racer->m_pUser, "Triple A!", 1, 0);
		if (GetGameMode() == eGameMode_Online)
		{
			GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(racer->m_pUser, "Pioneer", 1, 0);
			GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(racer->m_pUser, "SEGA Saturn Shiro", 1, 0);
			GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(racer->m_pUser, "Race Leader", 1, 0);
		}
		if (racer->m_pRacerStats->m_isLast != 0)
		{
			GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(racer->m_pUser, "Super Sonic Racer", 1, 0);
		}
	}
	if (RaceHandler::m_iNumActiveRacers == RaceHandler::kMaxRacers)
	{
		Racer* const first = RaceHandler::GetCar(RaceHandler::m_FinalPositions[0].m_racer);
		Racer* const second = RaceHandler::GetCar(RaceHandler::m_FinalPositions[1].m_racer);
		Racer* const third = RaceHandler::GetCar(RaceHandler::m_FinalPositions[2].m_racer);
		Racer* const fourth = RaceHandler::GetCar(RaceHandler::m_FinalPositions[3].m_racer);
		if (first != 0)
		{
			const int control = first->m_control;
			if (control != EControlType_AI && control != EControlType_RemoteAI && control != EControlType_Remote &&
				second != 0 && second->IsHumanControlled() != 0
				&& third != 0 && third->IsHumanControlled() != 0 && fourth != 0 && fourth->IsHumanControlled() != 0)
			{
				if (first->m_pUser != 0)
				{
					GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(first->m_pUser, "Team Sonic", 1, 0);
				}
				if (second->m_pUser != 0)
				{
					GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(second->m_pUser, "Team Sonic", 1, 0);
				}
				if (third->m_pUser != 0)
				{
					GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(third->m_pUser, "Team Sonic", 1, 0);
				}
				if (fourth->m_pUser != 0)
				{
					GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(fourth->m_pUser, "Team Sonic", 1, 0);
				}
			}
		}
	}
}

void RewardProcessing::FindInterestingStuff(int numRacers)
{
	const int numStickers = GameManager::ms_pSE_RTTI_SINGLETON->m_numStickers;
	Interesting* const found = new Interesting[numStickers];
	if (found == 0)
	{
		return;
	}
	Racer* racers[RaceHandler::kMaxRacers];
	for (int i = 0; i < numRacers; ++i)
	{
		Racer* racer = 0;
		if (RaceHandler::m_ppCar != 0 && i >= 0 && i < RaceHandler::m_iNumCarsInRace)
		{
			racer = RaceHandler::m_ppCar[i];
		}
		if (racer == 0 || racer->m_control == EControlType_AI || racer->m_control == EControlType_RemoteAI)
		{
			racer = 0;
		}
		racers[i] = racer;
	}
	Interesting* out = found;
	int count = 0;
	Interesting best = { 0, 0, 0 };
	for (int sticker = 0; sticker < numStickers; ++sticker)
	{
		if (numRacers <= 0)
		{
			continue;
		}
		unsigned int bestRacer = kNone;
		for (int i = 0; i < numRacers; ++i)
		{
			if (racers[i] == 0)
			{
				continue;
			}
			::User* const user = racers[i]->m_pUser;
			if (user == 0)
			{
				continue;
			}
			const unsigned int value = GameManager::ms_pSE_RTTI_SINGLETON->GetJustAwardedStickerValueByIndex(user, static_cast<unsigned int>(sticker));
			if (value != 0 && static_cast<int>(found[sticker].value) < static_cast<int>(value))
			{
				best.sticker = static_cast<unsigned int>(sticker);
				best.value = value;
				bestRacer = static_cast<unsigned int>(i);
			}
		}
		if (bestRacer != kNone)
		{
			++count;
			out->sticker = best.sticker;
			out->racer = bestRacer;
			out->value = best.value;
			++out;
		}
	}
	if (count <= static_cast<int>(kMaxShown))
	{
		m_count = count;
		for (int i = 0; i < m_count; ++i)
		{
			m_shown[i] = found[i];
		}
	}
	else
	{
		m_count = kMaxShown;
		unsigned int picks[kMaxShown] = { kNone, kNone, kNone, kNone, kNone };
		for (unsigned int slot = 0; slot < kMaxShown; ++slot)
		{
			unsigned int pick = kNone;
			while (pick != picks[0] && pick != picks[1] && pick != picks[2] && pick != picks[3] && pick != picks[4])
			{
				pick = static_cast<unsigned char>(static_cast<unsigned char>(RandGame.genrand_u32()) % static_cast<unsigned char>(m_count));
			}
			picks[slot] = pick;
			m_shown[slot] = found[pick];
		}
	}
	delete[] found;
}

// The end of a racer's race: a winner who finished properly also gets the race stickers; in a
// network game anyone else loses the "Triple A!" count.
void RewardProcessing::AwardRacerStickers(Racer* racer, int place)
{
	if (GetGameMode() == eGameMode_TimeAttack || racer == 0)
	{
		return;
	}
	if (place == 0 && RaceHandler::GetFinishReason(racer->m_index) == 1)
	{
		AwardRaceStickers(racer);
		AwardEndOfRaceStickers(racer, place);
		return;
	}
	if (Network_IsNetworkGame() && racer->m_pUser != 0)
	{
		GameManager::ms_pSE_RTTI_SINGLETON->ZeroSticker(racer->m_pUser, "Triple A!");
	}
	AwardEndOfRaceStickers(racer, place);
}
