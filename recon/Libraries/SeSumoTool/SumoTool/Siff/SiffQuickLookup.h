#pragma once
// Hand-written. A SumoTool quick lookup library chunk (QuickLookupLoader::Link/Unlink,
// QuickLookupManager::LinkObjectToQuickList): the chunk is a node of the quick lookup manager's
// list of libraries, then its hash table of {key, object} pairs (word 0 the bucket count, word 1 the
// seed, the pairs from word 2).
// Known: the class name (the console build's QuickLookupManager::RegisterQuickLookupLibrary takes a
// Siff::QuickLookup::Header). Guessed: the member names.

namespace Siff
{
	namespace QuickLookup
	{
		class Header
		{
		public:
			// the quick lookup manager's list links
			struct listHook
			{
				static Header*& GetNext(Header* node) { return node->m_pNext; }
				static Header*& GetPrevious(Header* node) { return node->m_pPrevious; }
			};

			Header* m_pNext;            // +0x0
			Header* m_pPrevious;        // +0x4
			unsigned int* m_pTable;     // +0x8
		};
	}
}
