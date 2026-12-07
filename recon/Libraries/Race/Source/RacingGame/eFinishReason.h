#pragma once
// Hand-written. Why a racer left the race (RaceHandler::AddFinisher,
// Race_GameTypeBase::PlayerEliminated). Race_GameTypeBase::ShowEliminatedSwipe
// shows, per reason, MODE_FINISHED, MODE_FINISHED, TIME_OVER, ELIMINATED, FAILED and TIME_OVER;
// RaceHandler::PerformTimeOutAction finishes the racers still running with TimeOver, and HotLap finishes
// the others with Beaten when one racer completes the challenge. The final order sorts TimeOver and
// Beaten finishers by position instead of race time.
// Known: the values and their texts. Assumed: the enumerator names.
enum eFinishReason
{
	eFinishReason_None = 0,
	eFinishReason_Finished = 1,
	eFinishReason_TimeOver = 2,
	eFinishReason_Eliminated = 3,
	eFinishReason_Failed = 4,
	eFinishReason_Beaten = 5,
};
