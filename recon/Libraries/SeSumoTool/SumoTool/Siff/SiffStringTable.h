#pragma once
// Hand-written. A text pack, the string table of a loaded SumoTool library (a text chunk, linked into
// the load set's SiffTextManager by TextLoader::Link, newest first): a hash table of name hash ->
// string. The bucket of a hash is (m_pStarts[hash % m_buckets] ^ hash) % m_buckets
// (SiffTextManager::GetString).
// Not verified against the running game. Known: the class name (the console build's
// SiffTextManager::RegisterTextPack takes a Siff::Text::Header). Guessed: the other names.

struct SiffStringEntry
{
	unsigned int m_hash;            // +0x00
	const char* m_pString;          // +0x04
};

namespace Siff
{
	namespace Text
	{
		class Header
		{
		public:
			// the text manager's list links
			struct listHook
			{
				static Header*& GetNext(Header* node) { return node->m_pNext; }
				static Header*& GetPrevious(Header* node) { return node->m_pPrevious; }
			};

			Header* m_pNext;                // +0x00 the next (older) table
			Header* m_pPrevious;            // +0x04
			unsigned int m_buckets;         // +0x08
			unsigned int* m_pStarts;        // +0x0C
			SiffStringEntry* m_pEntries;  // +0x10
		};
	}
}
