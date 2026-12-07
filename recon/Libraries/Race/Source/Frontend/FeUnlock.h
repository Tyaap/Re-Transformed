#pragma once
// Hand-written. One of the front end's queued "unlocked" pop-ups (cProgressUnlockHelpers): a record of
// 0xC bytes kept in a static array and listed by pointer (80 entries: the front end's 40, then the
// in-game 40).
// Known from the PC binary: the kind's hash ("CHARACTER", "TRACK", "MIRROR_TRACK", "GAME_MODE",
// "GP_CHAPTER", "WT_CHAPTER", "WT_EVENT", "SUPERMOD", "ALL_STAR_DIFFICULTY"), the value (the racer,
// track, grand prix, chapter or event hash), an extra word.
// Guessed: the member names.
struct FeUnlock
{
	unsigned int m_kind;
	unsigned int m_value;
	unsigned int m_extra;
};
