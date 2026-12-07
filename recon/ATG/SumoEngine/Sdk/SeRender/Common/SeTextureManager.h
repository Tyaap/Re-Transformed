#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeRender/Common/SeTexture.h"
#include "SlRender/Common/SlTexture.h"
#include "SeCore/Common/SeManagerBase.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

// what CreateRuntimeTexture (SeTexture.cpp) hands its render task (SeTexture_Tasks.cpp)
struct CreateRuntimeTextureData
{
    SeDefinitionTextureNode* m_pNode;
    SlTextureCreationParams m_params;
};

class SeTextureManager : public SeManagerBase
{
public:
    virtual ~SeTextureManager() {} // 0x00536FB0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00537440
    virtual int OnCreateObjects() override; // 0x00537030
    virtual SE_RTTI *GetSE_RTTI() const; // 0x00536EF0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00536EF0
    virtual SeManagerBase *GetManager() const; // 0x00536F00
    virtual int GetManagerListVisible(); // 0x00536F20
    virtual unsigned int GetMetaFileSerialise() const; // 0x00536F30
    virtual void SetMetaFileSerialise(unsigned int); // 0x00536F40
    virtual int OnOpen() override; // 0x0052CCC0
    virtual void OnDeleteObjects() override; // 0x00537080
    virtual void OnClose() override; // 0x0075B850

    SePtr<SeDefinitionTextureNode > CreateRuntimeTexture(SlTextureCreationParams &params);
    SePtr<SeDefinitionTextureNode > CreateRuntimeTexture(SlTextureCreationParams &params, void *data, int size);
    void OnCreateRuntimeTextureTask(SlRenderContext &context, void *data);
    static SE_RTTI m_SE_RTTI;  // 0x00EB9E80
    static SeTextureManager *ms_pSE_RTTI_SINGLETON;  // 0x00E9A388

    SeTextureManager();  // 0x00536EB0
    // CreateRuntimeTexture(SlTextureCreationParams&);  // 0x00537230
    // CreateRuntimeTexture(SlTextureCreationParams&, void*, int);  // 0x005372E0
    static void OnCreateObjects_RT_Task(SlRenderContext&, void*);  // 0x0054CD50
    void OnDeleteObjects_RT_Task(SlRenderContext&, void*);  // 0x0054CF10 [fp-callees]
    // OnCreateRuntimeTextureTask(SlRenderContext&, void*);  // 0x0054D050
};
