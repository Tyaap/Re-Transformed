#pragma once
// Hand-written. Why a soft reset back to the title screen was asked for (SoftResetManager::Reset; the
// type is handed to the callback, cFrontEndManager::SoftResetCallBack). SignIn: OnSignInPopUpClosed
// 0x00674B10 after the signed-in user changed (the callback also resets the player's game options);
// Invite: RaceNetworkManager on accepting a game invite. 1 and 2 are never asked for.
//
// Known: the values and who asks for them. Assumed: the names.
enum SoftResetType
{
	SoftResetType_None = 0,
	SoftResetType_SignIn = 3,
	SoftResetType_Invite = 4,
};
