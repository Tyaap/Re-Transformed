#pragma once
// Why a soft reset back to the title screen was asked for (SoftResetManager::Reset; the
// type is handed to the callback, cFrontEndManager::SoftResetCallBack). SignIn: SignOutMessageResultCallBack
// after the signed-in user changed (the callback also resets the player's game options);
// Invite: RaceNetworkManager on accepting a game invite. 1 and 2 are never asked for.
//
// Guessed: the names.
enum SoftResetType
{
	SoftResetType_None = 0,
	SoftResetType_SignIn = 3,
	SoftResetType_Invite = 4,
};
