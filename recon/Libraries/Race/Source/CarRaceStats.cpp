#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "Libraries/Race/Source/RaceEventHashes.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "Libraries/Race/Source/RacingGame/ScoringMove.h"
#include "Libraries/Race/Source/RacingGame/Track.h"

#include "Libraries/Navigation/Game/Source/Navigation.h"
#include <new>
#include "GenHashTable_FruitMachineAwards.h"
#include "MessageManager.h"
#include <math.h>
#include "Libraries/Race/Source/RacingGame/NavRacingLineRef.h"

#include "SeCore/Common/SeClockManager.h"
#include "World.h"
#include "Libraries/Race/Source/GameManager.h"
#include "HUDManager.h"
#include "Libraries/Race/Source/RacingGame/HudMsgParam.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// A racer's race bookkeeping: the racer, laps to do, the current lap and checkpoint, position, lap
// times, lap positions, the "before the start line" flag, the race distance (the copy the positions
// use is the following field), the score, lives (two adjacent fields), "finished" and the current
// checkpoint record (its checkpoint track distance).
// Members are written in the order of the original; the
// names of the m_unknown members (only Reset writes them) are placeholders.

void RacerStats::Reset(unsigned int keepResults)
{
	m_raceDistance = 0.0f;
	m_currentLap = 0;
	m_positionDistance = 0.0f;
	m_checkpoint = -1;
	m_position = 0;
	m_lastLapTime = -1.0f;
	m_lapsDone = 0;
	m_bestLapTime = -1.0f;
	m_newBestLap = 0;
	m_unknown24 = -1.0f;
	m_numLaps = 1;
	m_finishTime = 0.0f;
	for (int i = 0; i < 3; ++i)
	{
		m_lapTimes[i] = 0.0f;
	}
	for (int i = 0; i < 4; ++i)
	{
		m_unknown44[i] = 0;
	}
	for (int i = 0; i < 4; ++i)
	{
		m_lapCheckpointCounts[i] = 0;
	}
	for (int i = 0; i < 3; ++i)
	{
		m_lapPositions[i] = 0;
	}
	m_unknown78 = 0.0f;
	m_timerA4 = 0.0f;
	m_beforeStartLine = 1;
	m_surviveTime = 0.0f;
	m_unknown74 = 0;
	m_immuneTime = 0.0f;
	m_score = 0;
	m_laps = 0;
	m_rankChange = 0;
	m_lives = 3;                // three lives, three at the start
	m_startLives = 3;
	m_ghostLives = 0;
	m_team = 0;
	m_finished = 0;
	m_numChaos = 0;
	m_unknownC1 = 0;
	m_stunts = 0;
	m_weaponHits = 0;
	m_weaponsFired = 0;
	m_unknown88 = 0;
	if (keepResults == 0)
	{
		m_challengeType = -1;
		m_challengeProgress = 0;
		m_unknown9C = 0;
		m_fruitItem = -1;
		m_challengeTarget = 0;
	}
	m_swirlTime = 0.0f;
	m_medalsCollected = 0;
	m_failedDriftBoosts = 0;
	for (int i = 0; i < 4; ++i)
	{
		m_unknownD4[i] = 0;
	}
	m_isLast = 0;
	m_pStartInfo = 0;
}

// Init: a full reset (results kept), then the starting position (shown at once), the number of
// laps and no distance yet.
void RacerStats::Init(int position, int numLaps)
{
	Reset(1);
	m_raceDistance = 0.0f;
	m_numLaps = numLaps;
	m_positionDistance = 0.0f;
	m_shownPosition = position;
	m_position = position;
	m_overtakeStreak = 0;
}

void RacerStats::SetCurrentLap(int lap, unsigned int resetMarks)
{
	m_currentLap = lap;
	m_lapsDone = lap;
	if (resetMarks != 0)
	{
		m_beforeStartLine = 0;
	}
	unsigned int laps = static_cast<unsigned int>(lap) + 1;
	int found = 0;
	if (laps >= 3)
	{
		laps = 3;
	}
	const Racer* const racer = m_pRacer;
	const unsigned int mode = static_cast<unsigned int>(racer->m_driveMode);
	const float distance = racer->m_lineTracker.GetTrackDist();
	m_pStartInfo = RaceHandler::m_pTrack->CalcCurrentCheckpoint(distance, m_checkpoint, mode, laps, found);
}

void RacerStats::UpdateLapTime(float time)
{
	const int lap = m_currentLap;
	if (lap < 3)
	{
		m_lapTimes[lap] = time;
		return;
	}
	m_lapTimes[2] = time;
}

float RacerStats::GetCurrentTrackDistance(unsigned int forPositions)
{
	float distance;
	if (forPositions != 0)
	{
		distance = m_positionDistance;
	}
	else
	{
		distance = m_raceDistance;
	}
	return distance;
}

int RacerStats::GetLapPosition(unsigned int lapsAgo)
{
	const unsigned int index = 2 - lapsAgo;
	if (index <= 2)
	{
		return m_lapPositions[index];
	}
	return 0;
}

unsigned int RacerStats::GetIsMyRaceComplete()
{
	if (RaceHandler::m_eRaceType == ::eRaceType_Race)
	{
		const int numLaps = m_numLaps;
		if (numLaps <= 0)
		{
			return 0;
		}
		return m_currentLap >= numLaps;
	}
	else if (RaceHandler::m_eRaceType == ::eRaceType_Arena || RaceHandler::m_eRaceType == ::eRaceType_Challenge)
	{
		return m_finished;
	}
	return 0;
}

// the fruit machine challenge of the racer: its id (a hashed name) selects the kind of challenge; a
// few ids keep the previous kind
void RacerStats::SetFruitMachineChallenge(int challenge, int target)
{
	switch (challenge)
	{
	case FM_POWERUP_BLAST:
		m_challengeType = ScoringMove::kMove_POWERUP_BLAST;
		break;
	case FM_POWERUP_BLAST_DOUBLE:
		m_challengeType = ScoringMove::kMove_POWERUP_BLAST_DOUBLE;
		break;
	case FM_POWERUP_BLAST_TRIPLE:
		m_challengeType = ScoringMove::kMove_POWERUP_BLAST_TRIPLE;
		break;
	case FM_POWERUP_BOOST_OVERTAKE:
		m_challengeType = ScoringMove::kMove_POWERUP_BOOST_OVERTAKE_1;
		break;
	case FM_POWERUP_BOOST_DOUBLEOVERTAKE:
		m_challengeType = ScoringMove::kMove_POWERUP_BOOST_OVERTAKE_2;
		break;
	case FM_POWERUP_BOOST_TRIPLEOVERTAKE:
		m_challengeType = ScoringMove::kMove_POWERUP_BOOST_OVERTAKE_3;
		break;
	case FM_POWERUP_BOOST_RECOVERY:
		m_challengeType = ScoringMove::kMove_POWERUP_BOOST_RECOVERY;
		break;
	case FM_POWERUP_BOMB_HIT:
		m_challengeType = ScoringMove::kMove_POWERUP_BOMB;
		break;
	case FM_POWERUP_BOMB_FORWARD:
		m_challengeType = ScoringMove::kMove_POWERUP_BOMB_FORWARD;
		break;
	case FM_POWERUP_BOOST_CLEANBOOST:
		m_challengeType = ScoringMove::kMove_POWERUP_CLEANBOOST;
		break;
	case FM_POWERUP_RC_HIT:
		m_challengeType = ScoringMove::kMove_POWERUP_HOMINGWEAPON;
		break;
	case FM_POWERUP_ICECANNON_FULLYSHOT:
		m_challengeType = ScoringMove::kMove_POWERUP_ICECANNON_FULLYSHOT;
		break;
	case FM_POWERUP_ICECANNON_SCATTERSHOT:
		m_challengeType = ScoringMove::kMove_POWERUP_ICECANNON_SCATTERSHOT;
		break;
	case FM_POWERUP_ICECANNON_HIT:
		m_challengeType = ScoringMove::kMove_POWERUP_ICECANNON_HIT;
		break;
	case FM_POWERUP_BEES_HIT:
		m_challengeType = ScoringMove::kMove_POWERUP_BEES_HIT;
		break;
	case FM_POWERUP_BEES_DOUBLE:
		m_challengeType = ScoringMove::kMove_POWERUP_BEES_DOUBLE;
		break;
	case FM_POWERUP_BEES_TRIPLE:
		m_challengeType = ScoringMove::kMove_POWERUP_BEES_TRIPLE;
		break;
	case FM_POWERUP_FLIPPY_SURVIVED:
		m_challengeType = ScoringMove::kMove_POWERUP_FLIPPY_SURVIVED;
		break;
	case FM_POWERUP_SHIELD_PAYBACK:
		m_challengeType = ScoringMove::kMove_POWERUP_SHIELD_PAYBACK;
		break;
	case FM_POWERUP_SKILLSHOT_BLINDFIRE:
		m_challengeType = ScoringMove::kMove_POWERUP_SKILLSHOT_BLINDFIRE;
		break;
	case FM_POWERUP_SKILLSHOT_LONGREVERSE:
		m_challengeType = ScoringMove::kMove_POWERUP_SKILLSHOT_LONGREVERSE;
		break;
	case FM_POWERUP_SKILLSHOT_LONGSHOT:
		m_challengeType = ScoringMove::kMove_POWERUP_SKILLSHOT_LONGSHOT;
		break;
	case FM_RACE_FIRSTPLACE:
		m_challengeType = ScoringMove::kMove_RACE_FIRSTPLACE;
		break;
	case FM_RACE_SECONDPLACE:
		m_challengeType = ScoringMove::kMove_RACE_SECONDPLACE;
		break;
	case FM_RACE_THIRDPLACE:
		m_challengeType = ScoringMove::kMove_RACE_THIRDPLACE;
		break;
	case FM_RACE_FIRSTPLACE_1:
		m_challengeType = ScoringMove::kMove_RACE_FIRSTPLACE_1;
		break;
	case FM_RACE_FIRSTPLACE_2:
		m_challengeType = ScoringMove::kMove_RACE_FIRSTPLACE_2;
		break;
	case FM_RACE_FIRSTPLACE_3:
		m_challengeType = ScoringMove::kMove_RACE_FIRSTPLACE_3;
		break;
	case FM_RACE_OVERTAKE:
		m_challengeType = ScoringMove::kMove_RACE_OVERTAKE;
		break;
	case FM_RACE_OVERTAKE_DRIFTOVERTAKE:
		m_challengeType = ScoringMove::kMove_RACE_OVERTAKE_DRIFTOVERTAKE;
		break;
	case FM_RACE_OVERTAKE_SUPERDRIFTOVERTAKE:
		m_challengeType = ScoringMove::kMove_RACE_OVERTAKE_SUPERDRIFTOVERTAKE;
		break;
	case FM_RACE_OVERTAKE_MEGADRIFTOVERTAKE:
		m_challengeType = ScoringMove::kMove_RACE_OVERTAKE_MEGADRIFTOVERTAKE;
		break;
	case FM_POWERUP_SKILLSHOT_AIRHIT:
		m_challengeType = ScoringMove::kMove_SKILLSHOT_AIRHIT;
		break;
	case FM_POWERUP_SKILLSHOT_DRIFTHIT:
		m_challengeType = ScoringMove::kMove_SKILLSHOT_DRIFTHIT;
		break;
	case FM_POWERUP_SKILLSHOT_REVERSEHIT:
		m_challengeType = ScoringMove::kMove_SKILLSHOT_REVERSEHIT;
		break;
	case FM_TECHNICAL_DRIFTSTAGE_1:
		m_challengeType = ScoringMove::kMove_TECHNICAL_DRIFT_1;
		break;
	case FM_TECHINICAL_DRIFTSTAGE_2:
		m_challengeType = ScoringMove::kMove_TECHNICAL_DRIFT_2;
		break;
	case FM_TECHNICAL_DRIFTSTAGE_3:
		m_challengeType = ScoringMove::kMove_TECHNICAL_DRIFT_3;
		break;
	case FM_TECHNICAL_CLEANLAP:
		m_challengeType = ScoringMove::kMove_TECHNICAL_CLEANLAP;
		break;
	case FM_POWERUP_SKILLSHOT_BLOCKED:
		m_challengeType = ScoringMove::kMove_TECHNICAL_BLOCKED;
		break;
	case FM_TECHNICAL_EVADE_BARRELROLL:
		m_challengeType = ScoringMove::kMove_TECHNICAL_EVADED;
		break;
	case FM_POWERUP_SHIELD_ABSORBED:
		m_challengeType = ScoringMove::kMove_TECHNICAL_CAUGHT_WEAPON;
		break;
	case FM_TECHNICAL_COLLECT_SUPERPICKUP:
		m_challengeType = ScoringMove::kMove_TECHNICAL_SUPER_PICKUP;
		break;
	case FM_TECHNICAL_EVADE_BOOST:
		m_challengeType = ScoringMove::kMove_TECHNICAL_EVADE_BOOST;
		break;
	case FM_TECHNICAL_SWITCHDRIFT:
		m_challengeType = ScoringMove::kMove_TECHNICAL_SWITCHDRIFT;
		break;
	case FM_TECHNICAL_EVADE_BEES:
		m_challengeType = ScoringMove::kMove_TECHNICAL_EVADE_BEES;
		break;
	case FM_TECHNICAL_BARRELROLL_1:
		m_challengeType = ScoringMove::kMove_TECHNICAL_STUNT_ROLL_1;
		break;
	case FM_TECHNICAL_MULTIROLL:
	case FM_TECHNICAL_DOUBLE_ROLL:
		m_challengeType = ScoringMove::kMove_TECHNICAL_STUNT_ROLL_2;
		break;
	case FM_TECHNICAL_TRIPLE_ROLL:
		m_challengeType = ScoringMove::kMove_TECHNICAL_STUNT_ROLL_3;
		break;
	case FM_TECHNICAL_FLIP_1:
		m_challengeType = ScoringMove::kMove_TECHNICAL_STUNT_FLIP_1;
		break;
	case FM_TECHNICAL_DOUBLE_FLIP:
	case FM_TECHNICAL_MULTIFLIP:
		m_challengeType = ScoringMove::kMove_TECHNICAL_STUNT_FLIP_2;
		break;
	case FM_TECHNICAL_TRIPLE_FLIP:
		m_challengeType = ScoringMove::kMove_TECHNICAL_STUNT_FLIP_3;
		break;
	case FM_TECHNICAL_STUNT_COMBO2:
		m_challengeType = ScoringMove::kMove_TECHNICAL_STUNT_COMBO2;
		break;
	case FM_TECHNICAL_STUNT_COMBO3:
		m_challengeType = ScoringMove::kMove_TECHNICAL_STUNT_COMBO3;
		break;
	case FM_TECHNICAL_STUNT_TRANSFORM:
		m_challengeType = ScoringMove::kMove_TECHNICAL_STUNT_TRANSFORM;
		break;
	case FM_ALLSTAR_HIT:
		m_challengeType = ScoringMove::kMove_ALLSTAR_HIT;
		break;
	case FM_ALLSTAR_OVERTAKE:
		m_challengeType = ScoringMove::kMove_ALLSTAR_OVERTAKE;
		break;
	case FM_AGGRESSIVE_REVENGE:
		m_challengeType = ScoringMove::kMove_AGRESSIVE_REVENGE;
		break;
	case FM_TECHNICAL_RISKBOOST:
		m_challengeType = ScoringMove::kMove_NEAR_MISS_BOOST1;
		break;
	case FM_TECHNICAL_DANGERBOOST:
		m_challengeType = ScoringMove::kMove_NEAR_MISS_BOOST2;
		break;
	case FM_TECHNICAL_RECKLESSBOOST:
		m_challengeType = ScoringMove::kMove_NEAR_MISS_BOOST3;
		break;
	case FM_POWERUP_BOMB_TRIPLE:
	case FM_POWERUP_BOMB_DOUBLE:
	case FM_POWERUP_WARP_STEAL:
	case FM_POWERUP_FLIPPY_HIT:
	case FM_POWERUP_WARP_HIT:
		break;
	default:
		m_challengeType = -1;
		break;
	}
	m_challengeTarget = target;
	m_challengeProgress = target;
}

// a scoring move counts towards the fruit machine challenge when it is the challenge's move
void RacerStats::ModifyFruitMachineChallenge(int move, int count)
{
	if (m_challengeType == move)
	{
		m_challengeProgress -= count;
	}
}

// a challenge is set and its count is used up
int RacerStats::GetFruitMachineChallengeSuccess()
{
	return m_challengeType != -1 && m_challengeProgress < 1;
}

RacerStats::RacerStats(Racer* racer)
{
	m_pRacer = racer;
	Reset(0);
}

float RacerStats::GetCurrentLapTime()
{
	const int lap = m_currentLap;
	float time = GetLapTime(lap);
	if (lap > 0)
	{
		time -= GetLapTime(lap - 1);
	}
	return time;
}

float RacerStats::CalculateCurrentRaceDistance()
{
	Track* const track = RaceHandler::m_pTrack;
	if (Siff::NavData::Navigation::s_pNavigation == 0)
	{
		return 0.0f;
	}

	const float trackLength = Siff::NavData::Navigation::s_pNavigation->m_trackLength;
	const Racer* const racer = m_pRacer;
	const unsigned int driveMode = static_cast<unsigned int>(racer->m_driveMode);
	const float trackDistance = racer->m_lineTracker.GetTrackDist();

	// measured from the current checkpoint, or the start line of this lap
	float origin;
	const VehicleStartInfo* const checkpoint = m_pStartInfo;
	if (checkpoint == 0)
	{
		int lap = m_currentLap;
		if (m_beforeStartLine != 0)
		{
			--lap;
		}
		origin = track->GetStartlineTrackDist(driveMode, static_cast<unsigned int>(lap + 1));
	}
	else
	{
		origin = checkpoint->m_checkpoints[0];
	}

	float distance = trackDistance - origin;
	if (trackLength > 0.0f)
	{
		while (distance < 0.0f)
		{
			distance += trackLength;
		}
	}

	if (m_checkpoint < 0)
	{
		return distance - trackLength;
	}
	if (m_beforeStartLine != 0)
	{
		return trackLength * static_cast<float>(m_lapsDone - 1) + distance;
	}
	return trackLength * static_cast<float>(m_lapsDone) + distance;
}

float RacerStats::GetCurrentTrackDistance(float trackDistance, int lap, unsigned int driveMode)
{
	if (Siff::NavData::Navigation::s_pNavigation == 0 || RaceHandler::m_pTrack == 0)
	{
		return 0.0f;
	}

	const float trackLength = Siff::NavData::Navigation::s_pNavigation->m_trackLength;
	float distance = trackDistance - RaceHandler::m_pTrack->GetStartlineTrackDist(driveMode, static_cast<unsigned int>(lap + 1));
	if (trackLength > 0.0f)
	{
		while (distance < 0.0f)
		{
			distance += trackLength;
		}
	}
	return trackLength * static_cast<float>(lap) + distance;
}

float RacerStats::GetDistanceToStartFinishLineMetres()
{
	Track* const track = RaceHandler::m_pTrack;
	Racer* const racer = m_pRacer;
	if (Siff::NavData::Navigation::s_pNavigation == 0 || racer->m_lineTracker.m_location.m_pLine == 0)
	{
		return 0.0f;
	}
	const float trackLength = Siff::NavData::Navigation::s_pNavigation->m_trackLength;
	const unsigned int mode = static_cast<unsigned int>(racer->m_driveMode);
	const float distance = racer->m_lineTracker.GetTrackDist();
	float start;
	const VehicleStartInfo* const checkpoint = m_pStartInfo;
	if (checkpoint != 0)
	{
		start = checkpoint->m_checkpoints[0];
	}
	else
	{
		int lap = m_currentLap;
		if (m_beforeStartLine != 0)
		{
			--lap;
		}
		start = track->GetStartlineTrackDist(mode, static_cast<unsigned int>(lap + 1));
	}
	float past = distance - start;
	if (trackLength > 0.0f)
	{
		while (past < 0.0f)
		{
			past += trackLength;
		}
	}
	const float metresPerUnit = m_pRacer->m_lineTracker.m_location.m_pLine->m_length / trackLength;
	const float remaining = trackLength - past;
	return metresPerUnit * remaining;
}

float RacerStats::GetDistanceFromStartFinishLineMetres()
{
	Track* const track = RaceHandler::m_pTrack;
	Racer* const racer = m_pRacer;
	if (Siff::NavData::Navigation::s_pNavigation == 0 || racer->m_lineTracker.m_location.m_pLine == 0)
	{
		return 0.0f;
	}
	const float trackLength = Siff::NavData::Navigation::s_pNavigation->m_trackLength;
	const unsigned int mode = static_cast<unsigned int>(racer->m_driveMode);
	const float distance = racer->m_lineTracker.GetTrackDist();
	float start;
	const VehicleStartInfo* const checkpoint = m_pStartInfo;
	if (checkpoint != 0)
	{
		start = checkpoint->m_checkpoints[0];
	}
	else
	{
		int lap = m_currentLap;
		if (m_beforeStartLine != 0)
		{
			--lap;
		}
		start = track->GetStartlineTrackDist(mode, static_cast<unsigned int>(lap + 1));
	}
	float past = distance - start;
	if (trackLength > 0.0f)
	{
		while (past < 0.0f)
		{
			past += trackLength;
		}
	}
	const float metresPerUnit = m_pRacer->m_lineTracker.m_location.m_pLine->m_length / trackLength;
	return past * metresPerUnit;
}

// How far ahead of the other racer this one is, in metres: both distances along one racing line the
// two racers share, measured from the start line and counted in whole laps. With no line in common
// each racer's line is mapped to the other's.

float RacerStats::GetRaceDistanceInMetresTo(Racer* other)
{
	Siff::NavData::NavRacingLine* const myLine = m_pRacer->m_lineTracker.m_location.m_pLine;
	Siff::NavData::NavRacingLine* const otherLine = other->m_lineTracker.m_location.m_pLine;
	Siff::NavData::NavRacingLine* line = myLine;
	Siff::NavData::NavRacingLineRef* shared = other->m_lineTracker.FindRacingLineRef(line);
	if (shared == 0)
	{
		line = other->m_lineTracker.m_location.m_pLine;
		shared = m_pRacer->m_lineTracker.FindRacingLineRef(line);
	}
	NavRacingLineTracker* const start = RaceHandler::m_pTrack->GetStartlineLocation(m_pRacer->m_driveMode, 0);
	if (start == 0)
	{
		return 0.0f;
	}

	float startDistance;
	Siff::NavData::NavRacingLineRef* startRef = start->FindRacingLineRef(line);
	if (startRef == 0)
	{
		startRef = m_location.FindRacingLineRef(line);
	}
	if (startRef == 0)
	{
		m_location = start->m_location;
		m_location.m_pLine = line;
		m_location.UpdatePositionInternal(20.0f, 0x7FFFFFFF, -10, 1);
		startDistance = m_location.GetTrackDistInMetres();
	}
	else
	{
		const Siff::NavData::NavRacingLineSeg* const segment = line->GetSegment(startRef->m_segment);
		startDistance = segment->m_length * start->m_location.m_along + segment->m_trackDist;
	}
	const float toLineEnd = line->m_length - startDistance;

	float mine;
	float theirs;
	if (startRef != 0 && (myLine == otherLine || shared != 0))
	{
		if (line == myLine)
		{
			const Siff::NavData::NavRacingLineSeg* const segment = line->GetSegment(shared->m_segment);
			theirs = other->m_lineTracker.m_location.m_along * segment->m_length + segment->m_trackDist;
			mine = m_pRacer->m_lineTracker.m_location.GetTrackDistInMetres();
		}
		else
		{
			const Siff::NavData::NavRacingLineSeg* const segment = line->GetSegment(shared->m_segment);
			mine = m_pRacer->m_lineTracker.m_location.m_along * segment->m_length + segment->m_trackDist;
			theirs = other->m_lineTracker.m_location.GetTrackDistInMetres();
		}
	}
	else if (line == myLine)
	{
		mine = m_pRacer->m_lineTracker.m_location.GetTrackDistInMetres();
		theirs = other->m_lineTracker.GetDistanceOnTargetRacingLine(myLine);
	}
	else
	{
		mine = m_pRacer->m_lineTracker.GetDistanceOnTargetRacingLine(otherLine);
		theirs = other->m_lineTracker.m_location.GetTrackDistInMetres();
	}

	const float length = line->m_length;
	const float myDistance = fmod(toLineEnd + mine, length);
	const float theirDistance = fmod(toLineEnd + theirs, length);
	const int myLaps = m_beforeStartLine != 0 ? m_currentLap - 1 : m_currentLap;
	const RacerStats* const stats = other->m_pRacerStats;
	const int theirLaps = stats->m_beforeStartLine != 0 ? stats->m_currentLap - 1 : stats->m_currentLap;
	return (myDistance + length * static_cast<float>(myLaps)) - (theirDistance + static_cast<float>(theirLaps) * length);
}

void RacerStats::UpdateLaps()
{
	int slot = m_currentLap;
	if (slot >= 3)
	{
		slot = 2;
	}
	const float now = m_lapTimes[slot];
	m_lastLapTime = GetCurrentLapTime();
	m_lapPositions[0] = m_lapPositions[1];
	m_lapPositions[1] = m_lapPositions[2];
	const float previousBest = m_bestLapTime;
	m_lapPositions[2] = m_position + 1;
	m_newBestLap = 0;
	const float lap = m_lastLapTime;
	if ((m_bestLapTime < 0.0f || lap < m_bestLapTime) && 0.0f < lap && 0.0f < m_finishTime)
	{
		m_bestLapTime = lap;
	}
	m_newBestLap = previousBest < 0.0f ? 1 : (m_bestLapTime < previousBest);
	m_lapCheckpointCounts[0] = 0;
	m_lapCheckpointCounts[1] = 0;
	m_lapCheckpointCounts[2] = 0;
	m_lapCheckpointCounts[3] = 0;
	++m_lapsDone;
	const int laps = m_numLaps;
	if (laps <= 0 || m_currentLap < laps)
	{
		if (laps > 0)
		{
			::MessageManager::Send(MSG_LAP_COMPLETE, 0, m_pRacer, 0, 1);
		}
		++m_currentLap;
		m_finishTime = now;
		if (m_fruitItem != -1)
		{
			RaceHandler::ProcessLapFMGifts(m_pRacer, m_fruitItem, m_currentLap);
		}
		if (m_numLaps <= 0 && m_currentLap >= 3)
		{
			m_lapTimes[0] = m_lapTimes[1];
			m_lapTimes[1] = m_lapTimes[2];
		}
	}
	if (m_currentLap < 3)
	{
		m_lapTimes[m_currentLap] = now;
	}
	else
	{
		m_lapTimes[2] = now;
	}
	RaceHandler::RaceEventInterface(m_pRacer->m_index, ::kRaceEvent_LapDone, 0, 0);
}

// The start time of a lap from the three kept (the oldest first), or the nearest kept one (no PC
// copy: the same code is in GetCurrentLapTime, which computes the oldest lap again for each index).
float RacerStats::GetLapTime(unsigned int lap)
{
	int oldest = m_currentLap - 2;
	if (oldest < 0)
	{
		oldest = 0;
	}
	int slot = static_cast<int>(lap) - oldest;
	if (slot < 0)
	{
		slot = 0;
	}
	else if (slot >= 3)
	{
		slot = 2;
	}
	return m_lapTimes[slot];
}

float RacerStats::GetRacePercentage() const
{
	float percentage = 0.0f;
	const Racer* const racer = m_pRacer;
	if (Siff::NavData::Navigation::s_pNavigation != 0 && RaceHandler::m_iNumLaps > 0 && racer != 0)
	{
		const float distance = racer->m_pRacerStats->m_positionDistance;
		const float raceLength = Siff::NavData::Navigation::s_pNavigation->m_trackLength * RaceHandler::m_iNumLaps;
		const float done = distance / raceLength;
		if (done < 0.0f)
		{
			percentage = 0.0f;
		}
		else if (done > 1.0f)
		{
			percentage = 1.0f;
		}
		else
		{
			percentage = done;
		}
	}
	return percentage;
}

// Each update until the racer's race is finished: while the track has checkpoints for the drive
// mode and the racer is not teleporting, the current checkpoint follows its track
// distance; one passed forwards counts a lap unless the line was crossed backwards before,
// which a backward pass marks. The two timers run down by the frame time. A racer with a view
// (not in the control states 7, 8 or 9; never in race type 4) shows its position, and while its
// race goes on its lap and how far round the lap it is (0..1); a better position than shown
// lengthens the overtake streak (and while boosting gives the user the Glide Wing sticker), a
// worse one ends it. Last the race distance, kept as the position distance unless teleporting.

void RacerStats::Update()
{
	if (RaceHandler::GetIsFinished(m_pRacer->m_index))
	{
		return;
	}
	Track* const track = RaceHandler::m_pTrack;
	const unsigned int mode = static_cast<unsigned int>(m_pRacer->m_driveMode);
	if (track->GetNumCheckpoints(mode, 0) > 0 && !m_pRacer->IsInTeleportState(0))
	{
		int checkpoint = m_checkpoint;
		const float distance = m_pRacer->m_lineTracker.GetTrackDist();
		unsigned int laps = static_cast<unsigned int>(m_lapsDone) + 1;
		int passed = 0;
		if (laps >= 3)
		{
			laps = 3;
		}
		m_pStartInfo = track->CalcCurrentCheckpoint(distance, checkpoint, mode, laps, passed);
		if (passed == 1)
		{
			if (m_beforeStartLine == 0)
			{
				UpdateLaps();
			}
			m_beforeStartLine = 0;
		}
		else if (passed == -1)
		{
			m_beforeStartLine = 1;
		}
		m_checkpoint = checkpoint;
	}
	const float frameTime = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
	if (m_immuneTime > 0.0f)
	{
		m_immuneTime -= frameTime;
	}
	if (m_timerA4 > 0.0f)
	{
		m_timerA4 -= frameTime;
	}
	const Racer* const racer = m_pRacer;
	if (RaceHandler::m_eRaceType != ::eRaceType_Arena && racer != 0 && racer->m_control != EControlType_AI &&
		racer->m_control != EControlType_RemoteAI && racer->m_control != EControlType_Remote &&
		static_cast<int>(racer->m_view) >= 0)
	{
		HUD::MsgParam params[2];
		params[0].m_int = m_position;
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_POSITION_SET, m_pRacer->m_view, params, 1);
		if (GetIsMyRaceComplete() == 0)
		{
			float from = 0.0f;
			if (!(m_positionDistance < 0.0f))
			{
				from = GetDistanceFromStartFinishLineMetres();
			}
			const float to = GetDistanceToStartFinishLineMetres();
			params[0].m_int = m_currentLap;
			const float progress = from / (to + from);
			float shown = progress;
			if (progress < 0.0f)
			{
				shown = 0.0f;
			}
			else if (progress > 1.0f)
			{
				shown = 1.0f;
			}
			params[1].m_float = shown;
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_LAP_PROGRESS_SET, m_pRacer->m_view, params, 2);
			if (m_position != m_shownPosition)
			{
				if (m_position > m_shownPosition)
				{
					m_overtakeStreak = 0;
				}
				else
				{
					++m_overtakeStreak;
					if (m_pRacer->IsBoosting() != 0 && m_pRacer->m_pUser != 0 && !RaceHandler::GetIsFinished(m_pRacer->m_index))
					{
						GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(m_pRacer->m_pUser, "Glide Wing", 1, 0);
					}
				}
				m_shownPosition = m_position;
			}
		}
	}
	m_raceDistance = CalculateCurrentRaceDistance();
	if (!m_pRacer->IsInTeleportState(0))
	{
		m_positionDistance = m_raceDistance;
	}
}

RacerStats::~RacerStats()
{
}
