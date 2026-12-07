#pragma once
// Hand-written. Who drives a racer (Racer::m_control, GameConfig::AddCar): a local player's pad index
// (0 up, cStartGame passes the pad), the AI (7), a player on another machine (8, RacerNetworkService)
// or an AI racer of another machine (9). None (-1) is no controller (GamePause asks
// GetAudioOutputRoutingIndexFromControllerTypeAndSoundCat for it).
// Known: the values (cStartGame, the per-file AI/remote checks). Assumed: the enumerator names.
enum EControlTypes
{
	EControlType_None = -1,
	EControlType_Pad1 = 0,
	EControlType_AI = 7,
	EControlType_Remote = 8,
	EControlType_RemoteAI = 9,
};
