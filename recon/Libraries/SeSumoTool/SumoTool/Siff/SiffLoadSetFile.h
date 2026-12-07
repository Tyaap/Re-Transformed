#pragma once
// Hand-written: one file of a SumoTool package as a SiffLoadSet holds it (SiffLoadSet +0x4, two of them: the
// common file, then the file of the language). Known from SumoToolResourceLoadEvent::UnlinkSumoToolFile
//. Guessed: the names; the words between them are not read there. Not verified against the
// running game.
struct SiffLoadSetFile
{
	// every word cleared in order (SiffLoadSet::SiffLoadSet 0x004EF600 stores the two files' 18 words one by one)
	SiffLoadSetFile()
		: m_pData(0), m_size(0), m_unknown8(0), m_pRelocations(0), m_relocationSize(0), m_unknown14(0),
		m_pGpuData(0), m_gpuSize(0), m_unknown20(0)
	{
	}

	char* m_pData;                  // +0x00
	unsigned int m_size;            // +0x04
	unsigned int m_unknown8;        // +0x08
	char* m_pRelocations;           // +0x0C
	unsigned int m_relocationSize;  // +0x10
	unsigned int m_unknown14;        // +0x14
	char* m_pGpuData;               // +0x18
	unsigned int m_gpuSize;         // +0x1C
	unsigned int m_unknown20;        // +0x20
};

// The load set's flags word (+0x0) as its two bytes: SumoToolResourceLoadEvent::LinkSumoToolFile
// sets the first when it starts linking and the second when it is done (the unlink
// tests 0x100 of the word).
struct SiffLoadSetState
{
	unsigned char m_linking;        // +0x00
	unsigned char m_linked;         // +0x01
};
