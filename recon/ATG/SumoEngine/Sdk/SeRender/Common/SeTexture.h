#pragma once
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlRender/Common/SlTexture.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

// Base class given by hand (docs/Overrides.csv).
class SeDefinitionTextureNode : public SeDefinitionNode
{
public:
    SE_RTTI *GetSE_RTTI() const;
    SeManagerBase *GetManager() const;
    int GetManagerListVisible();
    unsigned int GetMetaFileSerialise() const;
    void SetMetaFileSerialise(unsigned int);
    void SetTexture(const SlResPtr<SlTexture > &texture);
    void OnCopyDataRuntimeTextureTask(SlRenderContext &context, void *data);
    void SetTexture(SlTexture *texture);
    SE_RTTI *GetSE_RTTIPtr() const;
    virtual void OnRegisterAttributes(SeAttribute *, SeMenu *) override {};  // slot 2, 0x0079C370 (folded: ret 8)
    static SE_RTTI m_SE_RTTI;  // 0x00E9D068
    SlResPtr<SlTexture > GetTexture() const;  // 0x004548A0
    // SetTexture(SlResPtr<SlTexture> const&);  // 0x00513510
    SeDefinitionTextureNode();  // 0x005370A0
    // GetSE_RTTI() const;  // 0x005370D0
    // GetManager() const;  // 0x005370E0
    // GetManagerListVisible();  // 0x00537100
    // GetMetaFileSerialise() const;  // 0x00537110
    // SetMetaFileSerialise(unsigned int);  // 0x00537120
    int OnScheduledForDeletion();  // 0x00537170
    ~SeDefinitionTextureNode();  // 0x00537390 [fp-callees]
    // SetTexture(SlTexture*);  // 0x00537450
    int OnCreatedObjectFromFile();  // 0x00537520
    // OnCopyDataRuntimeTextureTask(SlRenderContext&, void*);  // 0x0054D130

    SlResPtr<SlTexture > m_texture; // +0x80
    char m_unknown84[0x4];
    unsigned int m_unknown88; // +0x88
    unsigned int m_unknown8C; // +0x8C
};
