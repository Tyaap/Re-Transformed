#pragma once
// Hand-written. The audience (crowd) events: GameAudioManager::AddAudienceEvent(GAMAE) plays
// g_GameAudioManager_AudienceEventNames[event] (31 Wwise events "Play_Aud_<name>"); a value of 31 or
// more is dropped. None (32) is a scoring move's "no audience event" (ScoringMove::m_audienceEvent).
// Known: the values and their Wwise events. Assumed: the enumerator names (the event name without
// "Play_Aud_").
enum GAMAE
{
	GAMAE_PlNewLapLast = 0,
	GAMAE_PlNewLapLead = 1,
	GAMAE_PlNewLapOther = 2,
	GAMAE_PlPosOvertake = 3,
	GAMAE_PlPosOvertaken = 4,
	GAMAE_PlPosFallsLast = 5,
	GAMAE_PlPosTakesLead = 6,
	GAMAE_PlPosLoseFirstPlace = 7,
	GAMAE_PlTargetted = 8,
	GAMAE_PlIncomingAvoided = 9,
	GAMAE_PlWeaponPlayerHit = 10,
	GAMAE_PlWeaponHitOtherPlayer = 11,
	GAMAE_PlWeaponMissOtherPlayer = 12,
	GAMAE_PlWeaponHitSelf = 13,
	GAMAE_PlFall_AReachPrecipice = 14,
	GAMAE_PlFall_BStartFall = 15,
	GAMAE_PlFall_CRecover = 16,
	GAMAE_PlCollisionGlance = 17,
	GAMAE_PlCollisionOtherCar = 18,
	GAMAE_PlCollisionSuddenStop = 19,
	GAMAE_PlRaceFin1st = 20,
	GAMAE_PlRaceFin2ndor3rd = 21,
	GAMAE_PlRaceFinLowPos = 22,
	GAMAE_PlRaceFinLast = 23,
	GAMAE_Gen_StartLineup = 24,
	GAMAE_Gen_RaceStart = 25,
	GAMAE_Gen_RaceResults = 26,
	GAMAE_Gen_BigEvent = 27,
	GAMAE_ScoringSystemL1 = 28,
	GAMAE_ScoringSystemL2 = 29,
	GAMAE_ScoringSystemL3 = 30,
	GAMAE_None = 32,
};
