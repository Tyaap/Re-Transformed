#pragma once

namespace Siff { namespace Relocation { class Entry; }}

class KSiffChunkHandler
{
public:
    virtual ~KSiffChunkHandler() {} // 0x004E63E0
    virtual void Relocate(char*, const Siff::Relocation::Entry*) const; // 0x00497B10
    virtual void Link(char*, unsigned int, void*) const = 0;
    virtual void Unlink(char*, unsigned int) const = 0;
};

#include "SlMemory/Common/SlMemory.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/KeyFrameManager.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmTextureManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/TextManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/ObjectDefManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffLoadSetFile.h"

class SiffLoadSet
{
public:
    SiffLoadSet();
    static void *operator new(unsigned int size);
    static void operator delete(void *memory);
    // SiffLoadSet();  // 0x004EF600
    // ~SiffLoadSet();  // 0x006FD9B0

    union { unsigned short m_flags; SiffLoadSetState m_state; }; // +0x0
    SiffLoadSetFile m_files[2]; // +0x4
    char m_unknown4C[0x258];
    CustomTextureManager m_textures; // +0x2A4
    SiffTextManager m_texts; // +0x2AC
    KeyFrameManager m_keyFrames; // +0x2B4
    SiffObjectDefManager m_objectDefs; // +0x2BC
};
