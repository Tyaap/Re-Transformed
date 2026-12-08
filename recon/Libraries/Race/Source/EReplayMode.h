#pragma once
// The network replay mode (GameConfig::SetReplayMode, GameConfig::m_replayMode): GameStatePlayGame calls
// RaceNetReplay::StartRecording for Recording and StartPlaying for Playing. Guessed: the names.
enum EReplayMode
{
	EReplayMode_None = 0,
	EReplayMode_Recording = 1,
	EReplayMode_Playing = 2,
};
