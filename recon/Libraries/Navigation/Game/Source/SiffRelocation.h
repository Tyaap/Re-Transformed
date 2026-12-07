#pragma once
// Hand-written. A Siff file's relocation entry: after each data chunk comes a chunk of these
// (a type, 0 ends the list, and the offset in the data chunk of a pointer stored relative to the
// chunk's start). KSiffChunkHandler::Relocate adds the chunk's address to each such pointer.
namespace Siff
{
	namespace Relocation
	{
		class Entry
		{
		public:
			short m_type;                   // +0x0 0 ends the list
			short m_reserved;                 // +0x2
			int m_offset;                   // +0x4 of the pointer, from the chunk's start
		};
	}
}
