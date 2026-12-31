#pragma once
// Converts one chunk of a data file, a block of 32-bit classes, to this build's layouts.
//
// The data is taken apart into objects, found from the chunk's own object through the pointers of the layouts, and the plain
// bytes between them. Both are laid out again in the same order, the objects at their new size, and every offset in the data (a
// pointer before its relocation) and in the relocations is moved along. Every relocation must be on a pointer that a layout
// names, so a class whose layout is wrong or missing stops the conversion instead of being read wrongly.
#include "DataConvert.h"
#include "DataLayout.h"
#include "SlResourceDatabase/Common/SlResourceFile.h"
#include <map>
#include <vector>

namespace DataConvert
{
	// thrown by whatever stops a conversion
	struct Stop
	{
		Error m_error;
		unsigned int m_offset;
	};

	[[noreturn]] void Fail(Error error, unsigned int offset);

	size_t AlignUp(size_t value, size_t align);

	// a place in an object of the files, in this build's; false for bytes that belong to no member
	bool MapMember(const SetupPointerTable& layout, unsigned int offset, size_t& mapped, bool& pointer);

	// a run of a chunk's data: objects of one layout, or plain bytes (no layout)
	struct Piece
	{
		unsigned int m_start;
		unsigned int m_size;
		const SetupPointerTable* m_pLayout;
		unsigned int m_count;
		size_t m_newStart;
		size_t m_newSize;

		bool operator<(const Piece& other) const { return m_start < other.m_start; }
	};

	class ChunkConverter
	{
	public:
		// allPointers: the data comes without relocations, every pointer of a layout that is not 0 is an offset into it
		ChunkConverter(const unsigned char* data, unsigned int size, const SlResourceReloc* relocs, unsigned int relocCount, bool allPointers = false)
			: m_pData(data), m_size(size), m_pRelocs(relocs), m_relocCount(relocCount), m_allPointers(allPointers), m_newSize(0)
		{
		}

		void Convert(const SetupPointerTable& root);

		std::vector<unsigned char> m_newData;
		std::vector<SlResourceReloc> m_newRelocs;

	private:
		unsigned int ReadWord(unsigned int offset) const
		{
			if (offset > m_size || m_size - offset < 4)
			{
				Fail(kError_Damaged, offset);
			}
			unsigned int value;
			memcpy(&value, m_pData + offset, 4);
			return value;
		}

		void ReadRelocs();
		unsigned int CountToNext(unsigned int target, const SetupPointerTable& layout) const;
		unsigned int ReadCount(unsigned int object, const SetupPointerTable& layout, const Member& member, unsigned int target) const;
		void AddObjects(unsigned int start, const SetupPointerTable& layout, unsigned int count);
		void FollowPointers(unsigned int object, const SetupPointerTable& layout);
		void PlacePieces();
		void CopyObject(unsigned int object, const SetupPointerTable& layout, size_t newObject, const SetupPointerTable& whole);
		const Piece& FindPiece(unsigned int offset) const;
		size_t MapOffset(unsigned int offset, bool& pointer) const;
		void Put(size_t offset, const void* value, size_t size);
		void PutPointer(size_t offset, size_t value) { Put(offset, &value, sizeof(value)); }

		const unsigned char* m_pData;
		unsigned int m_size;
		const SlResourceReloc* m_pRelocs;
		unsigned int m_relocCount;
		bool m_allPointers;
		size_t m_newSize;

		std::map<unsigned int, unsigned int> m_slots;   // the relocated pointers: offset, flags
		std::vector<unsigned int> m_targets;            // the places in the data they lead to, in order
		std::map<unsigned int, Piece> m_objects;        // the objects found, by their start
		std::vector<Piece> m_pieces;                    // these and the bytes between them, in order
	};
}
