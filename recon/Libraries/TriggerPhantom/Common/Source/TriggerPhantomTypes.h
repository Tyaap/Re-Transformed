#pragma once
// The trigger phantom's record of the effects it has attached: bit 0 the boost pad glow, bit 1 the pursuit heart light
// (OnPostLoadResolve sets each bit once its effect is in place; OnCreate clears the whole word). Guessed: the names.
struct TriggerPhantomAttachedFlags
{
	unsigned int m_bBoostPad : 1;
	unsigned int m_bPursuitHeart : 1;
	unsigned int m_uRest : 30;
};
