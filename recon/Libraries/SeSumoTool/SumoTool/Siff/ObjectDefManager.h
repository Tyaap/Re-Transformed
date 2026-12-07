#pragma once
#include "Libraries/SeSumoTool/SumoTool/Siff/SumoList.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffKeyFrame.h"

class SiffObjectDefManager
{
public:
    void UnregisterObjectDefLibrary(Siff::Object::Header* library);  // no address of its own (inlined into ObjectLoader::Unlink)
    Siff::Object::TableEntry *GetObjectDef(unsigned int hash) const;  // 0x00496700
    ~SiffObjectDefManager();  // 0x0075B850 (folded empty body; called by SiffLoadSet::~SiffLoadSet)
    // GetObjectDef(unsigned int) const;  // 0x00496700
    void RegisterObjectDefLibrary(Siff::Object::Header*, SiffLoadSet*);  // 0x004EF9E0

    SumoList<Siff::Object::Header, Siff::Object::Header::listHook> m_libraries; // +0x0
};
