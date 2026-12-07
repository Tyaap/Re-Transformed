#pragma once
// Hand-written. One row of a fixed resource table (0x28 bytes): the type to load it as, its name
// (an SlStringT in a 0x20-byte slot whose last two words nothing touches) and a flag the loaders do
// not read; a zero type ends the table. The tables are statics with aggregate initializers
// (GameDataLoader's audio / weapon tables, the debug front end's test table): their dynamic
// initializers construct the names, their atexit destructors run the array destructor.
//
// Known: the layout (the initializers and the loaders), the struct name (the original's
// FrontEndManager::AddFrontEndResources(sGameFile*)). Assumed: the other names. Not verified against
// the running game.
#include "SlCore/Common/SlStringT.h"
#include "eResourceType.h"

struct sGameFile
{
	struct Name
	{
		Name(const char* text)
			: m_text(text)
		{
		}

		SlStringT<char> m_text;
	};

	::eResourceType m_type;             // +0x0
	Name m_name;                        // +0x4
	bool m_flag;                        // +0x24
};
