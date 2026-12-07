#pragma once
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeTArray.h"
#include "SeCore/Common/SeBaseClass.h"
#include "SeCore/Common/SeCallback.h"

class SeInstanceEntityNode;
class SeWindowNode;
class ShieldRenderInfo;
class SlRenderContext;
namespace SlSimdMath { class SlMatrix4; }

class ShieldManager : public SeBaseClass
{
public:
    virtual ~ShieldManager(); // 0x007FBFB0
    virtual void OnSeCallback(SeCallback, void*); // 0x007FB890

    void RemoveEntryTask(SlRenderContext &context, void *entity);
    ShieldManager();

    void UnregisterWindowCallbacks(SlRenderContext&, void*);  // 0x007FB730
    void UpdateWindowsTask(SlRenderContext&, void*);  // 0x007FB770
    void QueueReset();  // 0x007FB920
    void AddEntryTask(SlRenderContext&, void*);  // 0x007FB940
    void AddEntry(SeInstanceEntityNode*);  // 0x007FB9E0
    // RemoveEntryTask(SlRenderContext&, void*);  // 0x007FBAA0
    void SubmitWindows(SeInstanceEntityNode*, const SlSimdMath::SlMatrix4*, SeWindowNode**);  // 0x007FBB70
    // ShieldManager();  // 0x007FBD50
    // ~ShieldManager();  // 0x007FBE70
    void RemoveEntry(SeInstanceEntityNode*);  // 0x007FBF90

    int m_unknown4; // +0x4
    Se_TPointerArray<ShieldRenderInfo > m_entries; // +0x8
    int m_windowCallbacks; // +0x20
};

extern ShieldManager g_ShieldManager;                                       // 0x00BCF98C
