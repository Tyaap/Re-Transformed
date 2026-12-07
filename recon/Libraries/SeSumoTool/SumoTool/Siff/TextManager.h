#pragma once
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffStringTable.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SumoList.h"

class SiffTextManager
{
public:
    void RegisterTextPack(Siff::Text::Header* header, const char* name);  // no address of its own (inlined into TextLoader::Link)
    void UnregisterTextPack(Siff::Text::Header* header);  // no address of its own (inlined into TextLoader::Unlink)
    ~SiffTextManager();  // 0x0075B850 (folded empty body; called by SiffLoadSet::~SiffLoadSet)
    const char * GetString(unsigned int) const;  // 0x00496630

    SumoList<Siff::Text::Header, Siff::Text::Header::listHook> m_textPacks; // +0x0
};
