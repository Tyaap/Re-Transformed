#pragma once
#include "SiffStringTable.h"
#include "SumoList.h"

class SiffTextManager
{
public:
	void RegisterTextPack(Siff::Text::Header* header, const char* name);
	void UnregisterTextPack(Siff::Text::Header* header);
	~SiffTextManager();  // 0x0075B850 (empty body; called by SiffLoadSet::~SiffLoadSet)
	const char* GetString(unsigned int hash) const;  // 0x00496630

	SumoList<Siff::Text::Header, Siff::Text::Header::listHook> m_textPacks; // +0x0
};
