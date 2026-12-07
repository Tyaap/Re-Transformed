#pragma once
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SeCore/Common/SeManagerBase.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;
class SlRenderContext;

class SeTrailManager : public SeManagerBase
{
public:
    virtual ~SeTrailManager(); // 0x0067FA20
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0067F960
    virtual int OnCreateObjects() override; // 0x0067FCA0
    virtual void OnPostUpdate() override; // 0x0067FAD0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x0067F9C0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x0067F9C0
    virtual SeManagerBase * GetManager() const override; // 0x0067FA00
    virtual int GetManagerListVisible() override; // 0x0067F9D0
    virtual unsigned int GetMetaFileSerialise() const override; // 0x0067F9E0
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x0067F9F0
    virtual int OnOpen() override; // 0x0067F970
    virtual void OnDeleteObjects() override; // 0x0075B850
    virtual void OnClose() override; // 0x0075B850

    static SE_RTTI m_SE_RTTI;  // 0x00EB9500
    static SeTrailManager *ms_pSE_RTTI_SINGLETON;  // 0x00E9A430

    SeTrailManager();  // 0x0067F9A0
    void CreateObjectsTask(SlRenderContext&, void*);  // 0x0067FB90

    SlResPtr<SlVertexDeclaration > m_vertexDeclaration; // +0xD0
};
