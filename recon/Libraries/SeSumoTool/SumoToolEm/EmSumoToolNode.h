#pragma once
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeTArray.h"
#include "SeCore/Common/SePtr.h"
#include "SumoToolFile.h"
#include "eFaderOptions.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"

class EmSumoToolNode : public SeInstanceNode
{
public:
    virtual ~EmSumoToolNode(); // 0x0049D640
    virtual int OnCreate() override; // 0x0049D7F0
    virtual void OnRender() override; // 0x0049DC80
    virtual void OnUpdate() override; // 0x0049D8F0
    virtual int HaveGlobalsBeenLoaded() const; // 0x0049D4E0
    virtual void OnRenderDeferred(); // 0x0075B850

    void UnloadFile(SumoToolFile *);

    EmSumoToolNode();  // 0x0049D4F0
    // ~EmSumoToolNode();  // 0x0049D680
    // UnloadFile(SumoToolFile*);  // 0x0049D860
    static void FadeScreen(unsigned char, unsigned char, unsigned char, unsigned char, float, ::eFaderOptions);  // 0x0049D990 [callgraph3]
    static void SetCurrentFadeState(unsigned int, unsigned int);  // 0x0049D9F0
    static void ResetFade();  // 0x0049DA30
    static int IsFadeActive();  // 0x0049DA50
    void UpdateFader(float);  // 0x0049DA70
    void RenderFader(::eFaderOptions);  // 0x0049DC40

    Se_TPointerArray<SumoToolFile > m_files; // +0x80
    float m_unknown98; // +0x98
    int m_renders; // +0x9C
    int m_globalsLoaded; // +0xA0
    SePtr<SeNodeBase > m_renderTarget; // +0xA4
};
