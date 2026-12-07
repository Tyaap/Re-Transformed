#pragma once
// Hand-written. The network replay mode (GameConfig::SetReplayMode, GameConfig::m_replayMode):
// GameStatePlayGame calls RaceNetReplay::StartRecording for Recording and StartPlaying for Playing.
// Known: the values and what they start. Assumed: the names.
enum EReplayMode
{
	EReplayMode_None = 0,
	EReplayMode_Recording = 1,
	EReplayMode_Playing = 2,
};
