#pragma once
// Hand-written. The movie player handle's status (CriMvPlayer::m_state, criMvPly_GetStatus).
// The names: CRI Movie 2.68 (the type and the enumerators); the game's values agree with it (CriMvEasyPlayer::GetStatus).
enum CriMvPlyStatus
{
	CRIMVPLY_STATUS_STOP = 0,
	CRIMVPLY_STATUS_DECHDR = 1,
	CRIMVPLY_STATUS_WAIT_PREP = 2,
	CRIMVPLY_STATUS_PREP = 3,
	CRIMVPLY_STATUS_WAIT_PLAYING = 4,
	CRIMVPLY_STATUS_PLAYING = 5,
	CRIMVPLY_STATUS_WAIT_PLAYEND = 6,
	CRIMVPLY_STATUS_PLAYEND = 7,
	CRIMVPLY_STATUS_STOP_PROCESSING = 8,
	CRIMVPLY_STATUS_WAIT_STOP = 9,
	CRIMVPLY_STATUS_ERROR = 10
};
