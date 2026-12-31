#pragma once
// One of the front end's queued "unlocked" pop-ups (cProgressUnlockHelpers): a record of 0xC bytes kept in a static
// array and listed by pointer (80 entries: the front end's 40, then the in-game 40). Guessed: the member names.
namespace cProgressUnlockHelpers
{
	struct UnlockStruct
	{
		unsigned int m_kind;
		unsigned int m_value;
		unsigned int m_extra;
	};
}
