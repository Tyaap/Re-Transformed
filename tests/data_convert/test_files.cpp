// The conversion of the SumoTool files, the navigation data and the data tables: every member of every object is compared with the
// file's, every pointer followed in both. Built for x86 the first two must give the same bytes back.
#include "Libraries/DataConvert/Common/DataConvert.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffStringTable.h"
#include "Tools/ExcelConverter/GameFiles/Column.h"
#include "Tools/ExcelConverter/GameFiles/Worksheet.h"
#include "SlMemory/Common/SlMemory.h"
#include "test_data_convert.h"
#include "SlResourceDatabase/Common/SlResourceFile.h"
#include <malloc.h>
#include <map>
#include <set>
#include <stdio.h>
#include <string>
#include <string.h>
#include <vector>

// the engine's operator new and delete (SlMemory.h) on the C library's heap
static void* TestAlloc(unsigned int size, unsigned int, int, int) { return _aligned_malloc(size, 16); }
static void TestFree(void* memory, int) { _aligned_free(memory); }
static GameAllocatorFunctions g_testAllocator = { TestAlloc, TestFree };
GameAllocatorFunctions* g_pGlobalAllocator = &g_testAllocator;
GameAllocatorFunctions* GetGlobalAllocator() { return &g_testAllocator; }

using namespace DataConvert;
typedef std::vector<char> Bytes;

namespace
{
	const unsigned int kStringType = 0x5354;   // the converter is told the type, the tests use their own

	unsigned int Word(const char* data, size_t offset)
	{
		unsigned int value;
		memcpy(&value, data + offset, 4);
		return value;
	}

	// a file's data and the converted data, both with offsets for pointers
	struct Pair
	{
		const char* m_pFile;
		unsigned int m_fileSize;
		const char* m_pNew;
		unsigned int m_newSize;
		const char* m_pName;
		unsigned int m_classSize;   // what kMember_ClassSize becomes
		std::set<unsigned int> m_seen;
		unsigned int m_pointers;
		const std::set<unsigned int>* m_pAllSlots;   // and all relocated ones, which are not compared as data
		const std::set<unsigned int>* m_pSlots;   // a resource's relocated pointers into its own data (0: every pointer is one)
	};

	std::map<std::pair<std::string, unsigned int>, unsigned int> g_gaps;
	std::map<std::string, unsigned int> g_problems;
	bool IsRelocated(const Pair& p, unsigned int slot) { return p.m_pSlots == 0 || p.m_pSlots->find(slot) != p.m_pSlots->end(); }

	void Note(const char* what, const SetupPointerTable& layout, unsigned int offset)
	{
		char text[128];
		sprintf(text, "%s: %s, offset %x", what, layout.m_pName, offset);
		++g_problems[text];
	}

	unsigned int CountOf(const Pair& p, unsigned int file, const SetupPointerTable& layout, const Member& member)
	{
		for (unsigned int i = 0; i < layout.m_memberCount; ++i)
		{
			const Member& m = layout.m_pMembers[i];
			if (m.m_kind == kMember_Plain && m.m_offset == member.m_count)
			{
				unsigned int count = 0;
				memcpy(&count, p.m_pFile + file + m.m_fileOffset, m.m_size);
				return count;
			}
		}
		return 0;
	}

	// what the files hold in the padding: 0, or what their maker's allocators fill memory with
	bool IsFiller(unsigned int word)
	{
		return word == 0 || word == 0xADADADAD || word == 0x0BADF00D || word == 0xB00B1E55;
	}

	// The words of an object that no member names are padding: any others are told, they may be a missing member, which would be lost
	// in a 64-bit build. (WeaponPodDefinitionNode's before m_modelOffset is 0.4 in every file and nothing reads it.)
	void CheckGaps(const Pair& p, unsigned int file, const SetupPointerTable& layout)
	{
		std::vector<bool> named(layout.m_fileSize);
		for (unsigned int i = 0; i < layout.m_memberCount; ++i)
		{
			const Member& m = layout.m_pMembers[i];
			for (unsigned int at = m.m_fileOffset; at < m.m_fileOffset + FileSize(m) && at < layout.m_fileSize; ++at)
			{
				named[at] = true;
			}
		}
		for (unsigned int at = 0; at < layout.m_fileSize && file + at + 4 <= p.m_fileSize; at += 4)
		{
			if (!named[at] && !named[at + 3] && !IsFiller(Word(p.m_pFile, file + at)))
			{
				++g_gaps[std::make_pair(std::string(layout.m_pName), at)];
			}
		}
	}

	void Compare(Pair& p, unsigned int file, size_t here, const SetupPointerTable& layout)
	{
		const char* const where = p.m_pName;
		CheckGaps(p, file, layout);
		for (unsigned int i = 0; i < layout.m_memberCount; ++i)
		{
			const Member& m = layout.m_pMembers[i];
			const unsigned int from = file + m.m_fileOffset;
			const size_t to = here + m.m_offset;
			if (m.m_kind == kMember_Plain)
			{
				CHECK(to + m.m_size <= p.m_newSize && memcmp(p.m_pFile + from, p.m_pNew + to, m.m_size) == 0);
			}
			else if (m.m_kind == kMember_ClassSize)
			{
				CHECK(Word(p.m_pNew, to) == p.m_classSize);
			}
			else if (m.m_kind == kMember_Nested)
			{
				const unsigned int count = m.m_countKind == kCount_Member ? CountOf(p, file, layout, m) : static_cast<unsigned int>(m.m_size / m.m_pLayout->m_size);
				for (unsigned int k = 0; k < count; ++k)
				{
					Compare(p, from + k * m.m_pLayout->m_fileSize, to + k * m.m_pLayout->m_size, *m.m_pLayout);
				}
			}
			else
			{
				for (unsigned int k = 0; k < FileSize(m) / 4; ++k)
				{
					const unsigned int target = Word(p.m_pFile, from + k * 4);
					size_t newTarget;
					memcpy(&newTarget, p.m_pNew + to + k * sizeof(void*), sizeof(newTarget));
					if (!IsRelocated(p, from + k * 4))
					{
						// (an offset into another resource moves with that resource's members)
						const bool other = p.m_pAllSlots->find(from + k * 4 - 4) != p.m_pAllSlots->end() && p.m_pAllSlots->find(from + k * 4) != p.m_pAllSlots->end();
						CHECK(newTarget == target || other);
						if (newTarget != target && !other)
						{
							Note("changed value", layout, m.m_fileOffset);
						}
						continue;
					}
					CHECK((target == 0) == (newTarget == 0));
					if (target == 0 || target >= p.m_fileSize)
					{
						continue;
					}
					++p.m_pointers;
					CHECK(newTarget < p.m_newSize);
					if (newTarget >= p.m_newSize)
					{
						continue;
					}
					const SetupPointerTable* layoutThere = m.m_pLayout;
					unsigned int count = m.m_countKind == kCount_One || m.m_countKind == kCount_ByType ? 1 : m.m_countKind == kCount_None || m.m_countKind == kCount_Number || m.m_countKind == kCount_ToNext || m.m_countKind == kCount_ToNextByType || m.m_countKind == kCount_Relocated ? 0 : CountOf(p, file, layout, m);
					if (m.m_countKind == kCount_ByType)
					{
						layoutThere = m.m_pSelect(CountOf(p, file, layout, m));
					}
					if (count == 0)
					{
						// plain data, or an object another pointer leads to: these start with plain data
						const size_t length = p.m_fileSize - target < 4 ? p.m_fileSize - target : 4;
						const bool pointer = p.m_pAllSlots != 0 && p.m_pAllSlots->find(target) != p.m_pAllSlots->end();
						const bool same = pointer || memcmp(p.m_pFile + target, p.m_pNew + newTarget, length) == 0;
						CHECK(same);
						if (!same)
						{
							Note("leads to other data", layout, m.m_fileOffset);
						}
					}
					else
					{
						CHECK(newTarget % layoutThere->m_align == 0);
						if (p.m_seen.insert(target).second)
						{
							for (unsigned int item = 0; item < count; ++item)
							{
								Compare(p, target + item * layoutThere->m_fileSize, newTarget + item * layoutThere->m_size, *layoutThere);
							}
						}
					}
				}
			}
		}
	}

	void PrintFailure(const Failure& failure)
	{
		printf("  %s, chunk %x, type %x, offset %x\n", GetErrorText(failure.m_error), failure.m_chunk, failure.m_type, failure.m_offset);
	}

	void CompareChunk(const char* where, const char* file, const char* here, const SetupPointerTable& layout)
	{
		CHECK(Word(file, 0) == Word(here, 0) && Word(file, 12) == Word(here, 12));
		Pair p = { file + 16, Word(file, 8), here + 16, Word(here, 8), where, 0, {}, 0, 0, 0 };
		Compare(p, 0, 0, layout);
	}

	void CheckSumoTool(const char* where, const Bytes& data, const Bytes& relocs)
	{
		SumoToolFile converted = {};
		Failure failure = {};
		const bool ok = ConvertSumoTool(&data[0], static_cast<unsigned int>(data.size()), &relocs[0], static_cast<unsigned int>(relocs.size()), converted, &failure);
		// files with older layouts, which the 32-bit game does not know either: a text pack, fonts, a developer's model viewer
		const bool known = failure.m_error == kError_None || strstr(where, "loading_outrun") != 0 || strstr(where, "pause_menu") != 0
			|| strstr(where, "viewermodel") != 0;
		CHECK(ok && known);
		if (failure.m_error != kError_None)
		{
			if (!known)
			{
				PrintFailure(failure);
			}
			delete[] converted.m_pData;
			delete[] converted.m_pRelocs;
			return;
		}
		CHECK(converted.m_relocsSize == relocs.size());
		const char* here = converted.m_pData;
		const char* relocsHere = converted.m_pRelocs;
		const char* relocsFile = &relocs[0];
		for (const char* file = &data[0]; file < &data[0] + data.size(); file += Word(file, 4))
		{
			if (FindSumoToolLayout(Word(file, 0)) != 0)
			{
				CompareChunk(where, file, here, *FindSumoToolLayout(Word(file, 0)));
			}
			if (sizeof(void*) == 4)
			{
				CHECK(Word(file, 8) == Word(here, 8) && memcmp(file + 16, here + 16, Word(file, 8)) == 0);
				CHECK(memcmp(relocsFile, relocsHere, Word(relocsFile, 4)) == 0);
			}
			// each relocated pointer leads to the same data as the file's
			for (unsigned int i = 20; (Word(relocsFile, i) & 0xFFFF) != 0; i += 8)
			{
				size_t target;
				memcpy(&target, here + 16 + Word(relocsHere, i + 4), sizeof(target));
				CHECK((Word(relocsHere, i) & 0xFFFF) != 0 && target <= Word(here, 8) && (target == 0) == (Word(file + 16, Word(relocsFile, i + 4)) == 0));
			}
			here += Word(here, 4);
			relocsHere += Word(relocsHere, 4);
			relocsFile += Word(relocsFile, 4);
		}
		CHECK(here == converted.m_pData + converted.m_size);
		delete[] converted.m_pData;
		delete[] converted.m_pRelocs;
	}

	// a scene package's first buffer (.cpu.spc), each chunk by itself
	void CheckPackage(const char* where, const Bytes& data)
	{
		for (size_t start = 0; start < data.size();)
		{
			const SlResourceChunk& chunk = *reinterpret_cast<const SlResourceChunk*>(&data[start]);
			const char* const relocData = &data[start] + chunk.m_size;
			const unsigned int size = chunk.m_size + Word(relocData, 8);
			start += size;
			if (chunk.m_version != 34)
			{
				continue;
			}
			unsigned int newSize = 0;
			Failure failure = {};
			char* const block = static_cast<char*>(ConvertResources(&chunk, size, &newSize, &failure));
			const SetupPointerTable* const layout = FindResourceLayout(chunk.m_type);
			CHECK(block != 0 && failure.m_error == kError_None);
			if (block == 0 || failure.m_error != kError_None)
			{
				char text[128];
				sprintf(text, "%s, %s, offset %x", layout != 0 ? layout->m_pName : "?", GetErrorText(failure.m_error), layout != 0 && failure.m_offset < layout->m_fileSize ? failure.m_offset : 0xFFFF);
				if (++g_problems[text] == 1)
				{
					printf("  %s: chunk %x offset %x of %x: %s\n", where, static_cast<unsigned int>(start - size), failure.m_offset, chunk.m_dataSize, text);
				}
				FreeBlock(block);
				continue;
			}
			if (sizeof(void*) == 4)
			{
				// (collision meshes start at any byte in the files, at a word's address once converted)
				const bool same = newSize == size && memcmp(block, &chunk, 32) == 0;
				CHECK(same || strcmp(layout->m_pName, "SlResourceCollision") == 0);
				for (unsigned int at = 0; same && at < chunk.m_dataSize; ++at)
				{
					// (the padding is not copied)
					if (block[32 + at] != reinterpret_cast<const char*>(chunk.m_data)[at] && Word(block + 32, at / 4 * 4) != 0)
					{
						Note("other byte in the data", *layout, at < layout->m_fileSize ? at / 4 * 4 : 0xFFFF);
						break;
					}
				}
			}
			const SlResourceReloc* const relocs = reinterpret_cast<const SlResourceReloc*>(relocData + sizeof(SlResourceChunk));
			std::set<unsigned int> slots;
			std::set<unsigned int> all;
			for (unsigned int i = 0; i < Word(relocData, 32); ++i)
			{
				all.insert(relocs[i].m_offset);
				if ((relocs[i].m_flags & 3) == kReloc_ResourceOffset)
				{
					all.insert(relocs[i].m_offset + 4);
				}
				if ((relocs[i].m_flags & ~3u) == 0 && (relocs[i].m_flags & 3) == kReloc_Offset)
				{
					slots.insert(relocs[i].m_offset);
				}
			}
			Pair p = { reinterpret_cast<const char*>(chunk.m_data), chunk.m_dataSize, block + 32, Word(block, 12), where,
				static_cast<unsigned int>(layout->m_size), {}, 0, &all, &slots };
			Compare(p, 0, 0, *layout);
			FreeBlock(block);
		}
	}

	void CheckNavigation(const char* where, const Bytes& data)
	{
		unsigned int newSize = 0;
		Failure failure = {};
		char* const block = static_cast<char*>(ConvertNavigation(&data[0], static_cast<unsigned int>(data.size()), &newSize, &failure));
		if (Word(&data[0], 20) != 9)
		{
			CHECK(block == 0);   // the game does not read them either
			return;
		}
		CHECK(block != 0);
		if (block == 0)
		{
			PrintFailure(failure);
			return;
		}
		CompareChunk(where, &data[0], block, *GetNavigationLayout());
		CHECK(memcmp(&data[0] + Word(&data[0], 4), block + Word(block, 4), 16) == 0);   // the empty relocations
		if (sizeof(void*) == 4)
		{
			CHECK(memcmp(&data[16], block + 16, Word(&data[0], 8)) == 0);
		}
		FreeBlock(block);
	}

	// stringType: the hash of "string" in the game's files
	void CheckTable(const char* where, const Bytes& data, unsigned int stringType)
	{
		char* const block = static_cast<char*>(ConvertTable(&data[0], stringType));
		const char* const file = &data[0];
		const ExcelDataHeader* const header = reinterpret_cast<const ExcelDataHeader*>(block);
		CHECK(header->m_version == Word(file, 0) && header->m_worksheetCount == Word(file, 4));
		for (unsigned int s = 0; s < header->m_worksheetCount; ++s)
		{
			const unsigned int sheetAt = Word(file, 8 + s * 4);
			const Worksheet* const sheet = reinterpret_cast<const Worksheet*>(block + reinterpret_cast<size_t>(header->m_worksheets[s]));
			CHECK(sheet->m_nameHash == Word(file, sheetAt) && strcmp(sheet->m_name, file + sheetAt + 4) == 0 && sheet->m_columnCount == Word(file, sheetAt + 0x44));
			for (unsigned int c = 0; c < sheet->m_columnCount; ++c)
			{
				const unsigned int columnAt = Word(file, sheetAt + 0x48 + c * 4);
				const Column* const column = reinterpret_cast<const Column*>(block + reinterpret_cast<size_t>(sheet->m_columns[c]));
				CHECK(column->m_cellCount == Word(file, columnAt) && column->m_nameHash == Word(file, columnAt + 4) && strcmp(column->m_name, file + columnAt + 8) == 0);
				for (unsigned int i = 0; i < column->m_cellCount; ++i)
				{
					const unsigned int cellAt = columnAt + 0x48 + i * 12;
					const ColumnCell& cell = column->m_cells[i];
					CHECK(cell.m_hash == Word(file, cellAt) && cell.m_type == Word(file, cellAt + 4));
					CHECK(cell.m_type == stringType ? strcmp(block + reinterpret_cast<size_t>(cell.m_string), file + Word(file, cellAt + 8)) == 0
						: cell.m_uint == Word(file, cellAt + 8));
				}
			}
		}
		FreeBlock(block);
	}

	// files made here
	struct Maker
	{
		Bytes m_data;
		void Put(unsigned int value) { m_data.insert(m_data.end(), reinterpret_cast<char*>(&value), reinterpret_cast<char*>(&value) + 4); }
		void PutText(const char* text, size_t size)
		{
			const size_t start = m_data.size();
			m_data.resize(start + size, 0);
			memcpy(&m_data[start], text, strlen(text));
		}
	};

	void CheckBuiltInText()
	{
		const char* const where = "text pack";
		Maker data;
		const unsigned int words[] = { 'TXET', 0x50, 0x40, 0x44332211, 0, 0, 2, 0x14, 0x1C, 7, 9, 0x11, 0x2C, 0x12, 0x31 };
		for (unsigned int word : words) { data.Put(word); }
		data.PutText("Race", 5);
		data.PutText("Boost", 0x50 - 0x3C - 5);
		Maker relocs;
		const unsigned int relocWords[] = { 'OLER', 0x40, 0x2C, 0x44332211, 'TXET', 1, 0xC, 1, 0x10, 1, 0x20, 1, 0x28, 0, 0, 0 };
		for (unsigned int word : relocWords) { relocs.Put(word); }
		CheckSumoTool(where, data.m_data, relocs.m_data);

		// read as the game does
		SumoToolFile converted = {};
		Failure failure = {};
		CHECK(ConvertSumoTool(&data.m_data[0], 0x50, &relocs.m_data[0], 0x40, converted, &failure));
		const char* const base = converted.m_pData + 16;
		const Siff::Text::Header& header = *reinterpret_cast<const Siff::Text::Header*>(base);
		const SiffStringEntry* const entries = reinterpret_cast<const SiffStringEntry*>(base + reinterpret_cast<size_t>(header.m_pEntries));
		CHECK(header.m_buckets == 2 && entries[0].m_hash == 0x11 && entries[1].m_hash == 0x12);
		CHECK(strcmp(base + reinterpret_cast<size_t>(entries[0].m_pString), "Race") == 0);
		CHECK(strcmp(base + reinterpret_cast<size_t>(entries[1].m_pString), "Boost") == 0);
		delete[] converted.m_pData;
		delete[] converted.m_pRelocs;

		// damaged files are refused or converted, never read outside
		for (unsigned int at = 0; at < 0x50; at += 4)
		{
			Bytes bad(data.m_data);
			const unsigned int value = 0x7FFFFFF0;
			memcpy(&bad[at], &value, 4);
			SumoToolFile result = {};
			const bool ok = ConvertSumoTool(&bad[0], 0x50, &relocs.m_data[0], 0x40, result, &failure);
			CHECK(ok || failure.m_error != kError_None);
			delete[] result.m_pData;
			delete[] result.m_pRelocs;
		}
	}

	void CheckBuiltInTable()
	{
		Maker data;
		data.Put(1);
		data.Put(1);
		data.Put(0xC);
		data.Put(5);                       // the worksheet
		data.PutText("Sheet", 64);
		data.Put(1);
		data.Put(0x58);
		data.Put(3);                       // its column
		data.Put(6);
		data.PutText("Column", 64);
		const unsigned int cells[] = { 1, 2, 0x3F800000, 2, kStringType, 0x58 + 0x48 + 36, 3, kStringType, 0x58 + 0x48 + 41 };
		for (unsigned int word : cells) { data.Put(word); }
		data.PutText("text", 5);
		data.PutText("", 1);
		CheckTable("table", data.m_data, kStringType);
	}

	bool ReadFile(const std::string& name, Bytes& data)
	{
		FILE* const file = fopen(name.c_str(), "rb");
		if (file == 0)
		{
			return false;
		}
		fseek(file, 0, SEEK_END);
		data.resize(ftell(file));
		fseek(file, 0, SEEK_SET);
		const bool ok = !data.empty() && fread(&data[0], 1, data.size(), file) == data.size();
		fclose(file);
		return ok;
	}

	bool EndsWith(const std::string& text, const char* end)
	{
		return text.size() >= strlen(end) && text.compare(text.size() - strlen(end), std::string::npos, end) == 0;
	}

	unsigned int g_gameStringType;
}

void PrintNotes()
{
	for (const std::pair<const std::string, unsigned int>& problem : g_problems)
	{
		printf("  %u x %s\n", problem.second, problem.first.c_str());
	}
	for (const std::pair<const std::pair<std::string, unsigned int>, unsigned int>& gap : g_gaps)
	{
		printf("  not 0 and in no member: %s +%x (%u times)\n", gap.first.first.c_str(), gap.first.second, gap.second);
	}
}

void CheckBuiltInFiles()
{
	CheckBuiltInText();
	CheckBuiltInTable();
}

bool CheckFile(const char* name)
{
	const char* const where = name;
	const std::string text(name);
	Bytes data;
	Bytes relocs;
	if (text[0] == '@')
	{
		FILE* const list = fopen(name + 1, "r");
		CHECK(list != 0);
		char line[1024];
		while (list != 0 && fgets(line, sizeof(line), list) != 0)
		{
			line[strcspn(line, "\r\n")] = 0;
			CHECK(CheckFile(line));
		}
		if (list != 0)
		{
			fclose(list);
		}
		return true;
	}
	if (sscanf(name, "string=%x", &g_gameStringType) == 1)
	{
		return true;
	}
	const bool sumoTool = EndsWith(text, ".dat1");
	if (sumoTool || (EndsWith(text, ".dat") && ReadFile(text.substr(0, text.size() - 4) + ".rel", relocs)))
	{
		CHECK(ReadFile(text, data) && (!sumoTool || ReadFile(text.substr(0, text.size() - 4) + "rel1", relocs)));
		CheckSumoTool(name, data, relocs);
		return true;
	}
	if (EndsWith(text, ".cpu.spc"))
	{
		CHECK(ReadFile(text, data));
		CheckPackage(name, data);
		return true;
	}
	if (EndsWith(text, ".navpc"))
	{
		CHECK(ReadFile(text, data));
		CheckNavigation(name, data);
		return true;
	}
	if (EndsWith(text, ".dat") || EndsWith(text, ".zat"))
	{
		CHECK(ReadFile(text, data));
		CheckTable(name, data, g_gameStringType);
		return true;
	}
	return false;
}
