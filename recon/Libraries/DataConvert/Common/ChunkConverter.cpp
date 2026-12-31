#include "ChunkConverter.h"
#include <algorithm>
#include <string.h>

namespace
{
	using namespace DataConvert;

	enum
	{
		kFilePointer = 4,          // a pointer's size in the files
		kDataAlign = 16            // the most a place in the data is aligned to
	};

	unsigned int NestedCount(const Member& member)
	{
		return static_cast<unsigned int>(member.m_size / member.m_pLayout->m_size);
	}

	// a member's size in the files, the whole array
	unsigned int FileSize(const Member& member)
	{
		switch (member.m_kind)
		{
		case kMember_Pointer:
			return static_cast<unsigned int>(member.m_size / sizeof(void*)) * kFilePointer;
		case kMember_Nested:
			return NestedCount(member) * member.m_pLayout->m_fileSize;
		default:
			return static_cast<unsigned int>(member.m_size);
		}
	}

	bool IsTrailing(const Member& member)
	{
		return member.m_kind == kMember_Nested && member.m_countKind == kCount_Member;
	}

	// the bytes after a class's last member
	unsigned int TailPadding(const SetupPointerTable& layout)
	{
		unsigned int end = 0;
		for (unsigned int i = 0; i < layout.m_memberCount; ++i)
		{
			end = std::max(end, layout.m_pMembers[i].m_fileOffset + FileSize(layout.m_pMembers[i]));
		}
		return end < layout.m_fileSize ? layout.m_fileSize - end : 0;
	}

	bool LeadsIntoData(unsigned int flags)
	{
		return (flags & kReloc_KindMask) == kReloc_Offset && (flags & kReloc_TypeMask) == 0;
	}
}

void DataConvert::Fail(Error error, unsigned int offset)
{
	const Stop stop = { error, offset };
	throw stop;
}

size_t DataConvert::AlignUp(size_t value, size_t align)
{
	return (value + align - 1) / align * align;
}

// A place in an object of the files, in this build's. False for bytes that belong to no member. A trailing array is as long
// as the offset asks for.
bool DataConvert::MapMember(const SetupPointerTable& layout, unsigned int offset, size_t& mapped, bool& pointer)
{
	for (unsigned int i = 0; i < layout.m_memberCount; ++i)
	{
		const Member& member = layout.m_pMembers[i];
		if (offset < member.m_fileOffset || (offset - member.m_fileOffset >= FileSize(member) && !IsTrailing(member)))
		{
			continue;
		}
		const unsigned int into = offset - member.m_fileOffset;
		if (member.m_kind == kMember_Plain || member.m_kind == kMember_ClassSize)
		{
			mapped = member.m_offset + into;
			pointer = false;
			return true;
		}
		if (member.m_kind == kMember_Pointer)
		{
			mapped = member.m_offset + into / kFilePointer * sizeof(void*);
			pointer = true;
			return into % kFilePointer == 0;
		}
		const SetupPointerTable& item = *member.m_pLayout;
		if (!MapMember(item, into % item.m_fileSize, mapped, pointer))
		{
			return false;
		}
		mapped += member.m_offset + into / item.m_fileSize * item.m_size;
		return true;
	}
	return false;
}

namespace DataConvert
{
	void ChunkConverter::ReadRelocs()
	{
		for (unsigned int i = 0; i < m_relocCount; ++i)
		{
			const SlResourceReloc& reloc = m_pRelocs[i];
			const unsigned int value = ReadWord(reloc.m_offset);
			if (!m_slots.insert(std::make_pair(reloc.m_offset, reloc.m_flags)).second)
			{
				Fail(kError_Damaged, reloc.m_offset);
			}
			if (LeadsIntoData(reloc.m_flags))
			{
				if (value > m_size)
				{
					Fail(kError_Damaged, reloc.m_offset);
				}
				m_targets.push_back(value);
			}
			else if ((reloc.m_flags & kReloc_KindMask) == kReloc_ResourceOffset)
			{
				// the offset into the resource is the next pointer
				ReadWord(reloc.m_offset + kFilePointer);
				m_slots.insert(std::make_pair(reloc.m_offset + kFilePointer, static_cast<unsigned int>(kReloc_Null)));
			}
		}
		std::sort(m_targets.begin(), m_targets.end());
	}

	unsigned int ChunkConverter::CountToNext(unsigned int target, const SetupPointerTable& layout) const
	{
		const std::vector<unsigned int>::const_iterator next = std::upper_bound(m_targets.begin(), m_targets.end(), target);
		return ((next != m_targets.end() ? *next : m_size) - target) / layout.m_fileSize;
	}

	unsigned int ChunkConverter::ReadCount(unsigned int object, const SetupPointerTable& layout, const Member& member, unsigned int target) const
	{
		if (member.m_countKind == kCount_ToNext)
		{
			return CountToNext(target, *member.m_pLayout);
		}
		if (member.m_countKind == kCount_Relocated)
		{
			unsigned int entries = 0;
			const unsigned int most = CountToNext(target, *member.m_pLayout);
			while (entries < most && m_slots.find(target + entries * kFilePointer) != m_slots.end())
			{
				++entries;
			}
			return entries;
		}
		for (unsigned int i = 0; i < layout.m_memberCount; ++i)
		{
			const Member& counter = layout.m_pMembers[i];
			if (counter.m_kind == kMember_Plain && counter.m_offset == member.m_count)
			{
				unsigned int count = 0;
				const unsigned int offset = object + counter.m_fileOffset;
				if (counter.m_size > sizeof(count) || offset > m_size || m_size - offset < counter.m_size)
				{
					Fail(kError_Damaged, offset);
				}
				memcpy(&count, m_pData + offset, counter.m_size);
				return count;
			}
		}
		Fail(kError_Damaged, object);
	}

	// Objects found: once each, though several pointers may lead to them.
	void ChunkConverter::AddObjects(unsigned int start, const SetupPointerTable& layout, unsigned int count)
	{
		Piece piece = { start, 0, &layout, count, 0, 0 };
		unsigned long long size = static_cast<unsigned long long>(count) * layout.m_fileSize;
		unsigned long long newSize = static_cast<unsigned long long>(count) * layout.m_size;
		for (unsigned int i = 0; i < layout.m_memberCount; ++i)
		{
			// the array at the end is as long as its count says, not as declared
			const Member& member = layout.m_pMembers[i];
			if (IsTrailing(member))
			{
				if (count != 1)
				{
					Fail(kError_Damaged, start);
				}
				const unsigned long long items = ReadCount(start, layout, member, 0);
				size = member.m_fileOffset + items * member.m_pLayout->m_fileSize;
				newSize = member.m_offset + items * member.m_pLayout->m_size;
			}
		}
		if (size == 0)
		{
			return;
		}
		if (start < m_size && size > m_size - start && size - (m_size - start) <= TailPadding(layout))
		{
			// the padding after a chunk's last object is not in the file
			const unsigned long long missing = size - (m_size - start);
			size -= missing;
			newSize -= layout.m_size == layout.m_fileSize ? missing : 0;
		}
		if (start > m_size || size > m_size - start)
		{
			Fail(kError_Damaged, start);
		}
		piece.m_size = static_cast<unsigned int>(size);
		piece.m_newSize = static_cast<size_t>(newSize);
		std::map<unsigned int, Piece>::const_iterator next = m_objects.lower_bound(start);
		if (next != m_objects.end() && next->first == start && next->second.m_pLayout == piece.m_pLayout && next->second.m_size == piece.m_size)
		{
			return;
		}
		if (next != m_objects.end() && next->first - start < piece.m_size)
		{
			Fail(kError_Overlap, start);
		}
		if (next != m_objects.begin() && start - (--next)->first < next->second.m_size)
		{
			Fail(kError_Overlap, start);
		}
		m_objects[start] = piece;
		for (unsigned int i = 0; i < count; ++i)
		{
			FollowPointers(start + i * layout.m_fileSize, layout);
		}
	}

	void ChunkConverter::FollowPointers(unsigned int object, const SetupPointerTable& layout)
	{
		for (unsigned int i = 0; i < layout.m_memberCount; ++i)
		{
			const Member& member = layout.m_pMembers[i];
			const unsigned int start = object + member.m_fileOffset;
			if (member.m_kind == kMember_Nested)
			{
				const unsigned int count = IsTrailing(member) ? ReadCount(object, layout, member, 0) : NestedCount(member);
				for (unsigned int item = 0; item < count; ++item)
				{
					FollowPointers(start + item * member.m_pLayout->m_fileSize, *member.m_pLayout);
				}
			}
			else if (member.m_kind == kMember_Pointer)
			{
				for (unsigned int slot = start; slot < start + FileSize(member); slot += kFilePointer)
				{
					const unsigned int value = ReadWord(slot);
					const std::map<unsigned int, unsigned int>::const_iterator reloc = m_slots.find(slot);
					if (reloc == m_slots.end() && !(m_allPointers && value != 0))
					{
						if (value != 0 && member.m_countKind != kCount_Number)
						{
							Fail(kError_NotRelocated, slot);
						}
					}
					else
					{
						if (reloc == m_slots.end())
						{
							m_slots.insert(std::make_pair(slot, static_cast<unsigned int>(kReloc_Offset)));
						}
						const std::map<unsigned int, unsigned int>::const_iterator set = m_slots.find(slot);
						if (!m_allPointers && !LeadsIntoData(set->second))
						{
							continue;
						}
						if (member.m_countKind == kCount_One)
						{
							AddObjects(value, *member.m_pLayout, 1);
						}
						else if (member.m_countKind == kCount_ByType || member.m_countKind == kCount_ToNextByType)
						{
							const SetupPointerTable* const target = member.m_pSelect(ReadCount(object, layout, member, value));
							if (target == 0)
							{
								Fail(kError_UnknownType, slot);
							}
							AddObjects(value, *target, member.m_countKind == kCount_ByType ? 1 : CountToNext(value, *target));
						}
						else if (member.m_countKind != kCount_None && member.m_countKind != kCount_Number)
						{
							AddObjects(value, *member.m_pLayout, ReadCount(object, layout, member, value));
						}
					}
				}
			}
		}
	}

	// The bytes between the objects become pieces of their own, then each piece gets its new place: an object where its class
	// can be and at least as aligned as it was, plain bytes aligned exactly as they were.
	void ChunkConverter::PlacePieces()
	{
		unsigned int end = 0;
		for (std::map<unsigned int, Piece>::const_iterator it = m_objects.begin();; ++it)
		{
			const unsigned int start = it != m_objects.end() ? it->first : m_size;
			if (start > end)
			{
				const Piece gap = { end, start - end, 0, 0, 0, start - end };
				m_pieces.push_back(gap);
			}
			if (it == m_objects.end())
			{
				break;
			}
			m_pieces.push_back(it->second);
			end = start + it->second.m_size;
		}
		for (size_t i = 0; i < m_pieces.size(); ++i)
		{
			Piece& piece = m_pieces[i];
			if (piece.m_pLayout == 0)
			{
				m_newSize += (piece.m_start - m_newSize) % kDataAlign;
			}
			else
			{
				size_t align = piece.m_pLayout->m_align;
				while (align < kDataAlign && piece.m_start % (align * 2) == 0)
				{
					align *= 2;
				}
				m_newSize = AlignUp(m_newSize, align);
			}
			piece.m_newStart = m_newSize;
			m_newSize += piece.m_newSize;
		}
	}

	const Piece& ChunkConverter::FindPiece(unsigned int offset) const
	{
		Piece key = { offset, 0, 0, 0, 0, 0 };
		std::vector<Piece>::const_iterator it = std::upper_bound(m_pieces.begin(), m_pieces.end(), key);
		if (it == m_pieces.begin())
		{
			Fail(kError_Damaged, offset);
		}
		return *--it;
	}

	size_t ChunkConverter::MapOffset(unsigned int offset, bool& pointer) const
	{
		pointer = false;
		if (offset == m_size)
		{
			return m_newSize;
		}
		const Piece& piece = FindPiece(offset);
		const unsigned int into = offset - piece.m_start;
		if (piece.m_pLayout == 0)
		{
			return piece.m_newStart + into;
		}
		// one object after the other; an array at the end belongs to the only one
		const unsigned int index = piece.m_count == 1 ? 0 : into / piece.m_pLayout->m_fileSize;
		size_t mapped;
		if (!MapMember(*piece.m_pLayout, into - index * piece.m_pLayout->m_fileSize, mapped, pointer))
		{
			Fail(kError_UnknownPointer, offset);
		}
		return piece.m_newStart + index * piece.m_pLayout->m_size + mapped;
	}

	void ChunkConverter::Put(size_t offset, const void* value, size_t size)
	{
		if (offset > m_newData.size() || m_newData.size() - offset < size)
		{
			Fail(kError_Damaged, 0);
		}
		memcpy(&m_newData[offset], value, size);
	}

	// the members but the pointers, which stay 0 for the relocations; whole: the class of the object they are all in
	void ChunkConverter::CopyObject(unsigned int object, const SetupPointerTable& layout, size_t newObject, const SetupPointerTable& whole)
	{
		for (unsigned int i = 0; i < layout.m_memberCount; ++i)
		{
			const Member& member = layout.m_pMembers[i];
			if (member.m_kind == kMember_Plain)
			{
				Put(newObject + member.m_offset, m_pData + object + member.m_fileOffset, member.m_size);
			}
			else if (member.m_kind == kMember_ClassSize)
			{
				// another size is a class of another version, which stays recognizable
				unsigned int size = ReadWord(object + member.m_fileOffset);
				size = size == whole.m_fileSize ? static_cast<unsigned int>(whole.m_size) : size + (sizeof(void*) != 4 ? 0x80000000 : 0);
				Put(newObject + member.m_offset, &size, sizeof(size));
			}
			else if (member.m_kind == kMember_Pointer && member.m_countKind == kCount_Number)
			{
				for (unsigned int slot = 0; slot < FileSize(member); slot += kFilePointer)
				{
					if (m_slots.find(object + member.m_fileOffset + slot) == m_slots.end())
					{
						PutPointer(newObject + member.m_offset + slot / kFilePointer * sizeof(void*), ReadWord(object + member.m_fileOffset + slot));
					}
				}
			}
			else if (member.m_kind == kMember_Nested)
			{
				const unsigned int count = IsTrailing(member) ? ReadCount(object, layout, member, 0) : NestedCount(member);
				for (unsigned int item = 0; item < count; ++item)
				{
					CopyObject(object + member.m_fileOffset + item * member.m_pLayout->m_fileSize, *member.m_pLayout,
						newObject + member.m_offset + item * member.m_pLayout->m_size, whole);
				}
			}
		}
	}

	void ChunkConverter::Convert(const SetupPointerTable& root)
	{
		ReadRelocs();
		AddObjects(0, root, 1);
		PlacePieces();
		m_newData.assign(m_newSize, 0);
		for (size_t i = 0; i < m_pieces.size(); ++i)
		{
			const Piece& piece = m_pieces[i];
			if (piece.m_pLayout == 0)
			{
				Put(piece.m_newStart, m_pData + piece.m_start, piece.m_size);
				continue;
			}
			for (unsigned int item = 0; item < piece.m_count; ++item)
			{
				CopyObject(piece.m_start + item * piece.m_pLayout->m_fileSize, *piece.m_pLayout, piece.m_newStart + item * piece.m_pLayout->m_size, *piece.m_pLayout);
			}
		}
		if (m_allPointers)
		{
			for (std::map<unsigned int, unsigned int>::const_iterator it = m_slots.begin(); it != m_slots.end(); ++it)
			{
				bool ignored;
				PutPointer(MapOffset(it->first, ignored), MapOffset(ReadWord(it->first), ignored));
			}
		}
		for (unsigned int i = 0; i < m_relocCount; ++i)
		{
			SlResourceReloc reloc = m_pRelocs[i];
			const unsigned int value = ReadWord(reloc.m_offset);
			bool pointer;
			const size_t slot = MapOffset(reloc.m_offset, pointer);
			if (!pointer)
			{
				Fail(kError_UnknownPointer, reloc.m_offset);
			}
			bool ignored;
			PutPointer(slot, LeadsIntoData(reloc.m_flags) ? MapOffset(value, ignored) : value);
			if ((reloc.m_flags & kReloc_KindMask) == kReloc_ResourceOffset)
			{
				const size_t next = MapOffset(reloc.m_offset + kFilePointer, pointer);
				if (!pointer || next != slot + sizeof(void*))
				{
					Fail(kError_UnknownPointer, reloc.m_offset + kFilePointer);
				}
				size_t target = 0;
				if (value != 0)
				{
					const SetupPointerTable* const other = FindResourceLayout(reloc.m_flags >> kReloc_TypeShift);
					if (other == 0 || !MapMember(*other, ReadWord(reloc.m_offset + kFilePointer), target, ignored))
					{
						Fail(kError_UnknownTarget, reloc.m_offset);
					}
				}
				PutPointer(next, target);
			}
			reloc.m_offset = static_cast<unsigned int>(slot);
			m_newRelocs.push_back(reloc);
		}
	}
}
