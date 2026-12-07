#pragma once
// Hand-written: the state of c3dManager's navigation animation (+0x454): finished, and played
// forwards. AttachAssetsForNavigation clears both with one 16-bit store, so the
// manager holds it in a union with the word (m_navigationState). Guessed: the names.
struct c3dManagerNavigation
{
	unsigned char m_done;       // +0x0 1: the animation has finished (and the islands moved)
	unsigned char m_forward;    // +0x1 1: played forwards
};
