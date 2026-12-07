#pragma once
#include "SeCore/Common/SePtr.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmRuntimeTextureManager.h"
#include "SeCore/Common/SeManagerBase.h"

class EmSumoToolNode;
class SE_RTTI;
class SceneManager;
class SeAttribute;
class SeMenu;
class SiffRendererEm;

class EmSumoToolManager : public SeManagerBase
{
public:
    virtual ~EmSumoToolManager(); // 0x0049D060
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0079C370
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x0049CFD0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x0049CFD0
    virtual SeManagerBase * GetManager() const override; // 0x0049CFE0
    virtual int GetManagerListVisible() override; // 0x0049D000
    virtual unsigned int GetMetaFileSerialise() const override; // 0x0049D010
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x0049D020
    virtual int OnOpen() override; // 0x0049D0F0
    virtual void OnPostManagersInitialised() override; // 0x0049D280
    virtual void OnDeleteObjects() override; // 0x0075B850
    virtual void OnClose() override; // 0x0049D1E0
    virtual SceneManager * GetSceneManager(); // 0x0049D450
    virtual ST_EmRuntimeTextureManager * GetTextureManager(); // 0x0049D460
    virtual SiffRendererEm * GetRenderer(); // 0x0049D470

    static EmSumoToolManager *ms_pSE_RTTI_SINGLETON;  // 0x00E9A3FC
    EmSumoToolManager() : m_pTextureManager(0), m_pRenderer(0) { SetUidName("EmSumoToolManager", 1); }
    static SE_RTTI m_SE_RTTI;  // 0x00E9CBA8

    ST_EmRuntimeTextureManager * m_pTextureManager; // +0xD0
    SiffRendererEm * m_pRenderer; // +0xD4
    SePtr<EmSumoToolNode> m_node; // +0xD8
};
