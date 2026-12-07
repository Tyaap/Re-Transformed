#pragma once
#include "SeCore/Common/SePtr.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlRender/Common/SlTexture.h"
#include "SeRender/Common/SeTexture.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;
namespace SlSimdMath { class SlVector4; }

class ScreenSplashDefNode : public SeDefinitionNode
{
public:
    // m_iEffectType values; enumerator names from the EffectType attribute enum strings, type name guessed
    enum EEffectType
    {
        EffectType_WaterSplash, EffectType_LavaSplash
    };
    virtual ~ScreenSplashDefNode(); // 0x00654FC0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00656F20
    virtual int OnScheduledForDeletion() override; // 0x00656560
    virtual SeOnGameResult OnGameStart(unsigned int) override; // 0x00654340
    virtual SeOnGameResult OnGameStop(unsigned int) override; // 0x00659320
    virtual int OnPostLoadResolve() override; // 0x006592E0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00654EA0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00654EA0
    virtual SeManagerBase * GetManager() const override; // 0x00654EE0
    virtual int GetManagerListVisible() override; // 0x00654EB0
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00654EC0
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00654ED0
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x00655000

    void FindTextureByHash(unsigned int, unsigned int, SePtr<SeDefinitionTextureNode > &, SlResPtr<SlTexture > &);
    int HasTextures() const;  // 0x00653280 (name guessed: thiscall, the node in ecx at 006EB1BC)
    static SE_RTTI m_SE_RTTI;  // 0x00EB0B18

    void StoreOrRestoreHashes(unsigned int);  // 0x006540A0
    ScreenSplashDefNode();  // 0x00654C90 [file-fp]
    // ~ScreenSplashDefNode();  // 0x00654F00
    void ScheduleForDeleteTask(SlRenderContext&, void*);  // 0x006550E0
    void UpdateTextureNodeHashes();  // 0x00656350
    void InitialiseTextures(unsigned int);  // 0x006567A0
    void OnGameStopTask(SlRenderContext&, void*);  // 0x00659060

    SePtr<SeDefinitionTextureNode > m_normalTextureNodes[3]; // +0x80
    SePtr<SeDefinitionTextureNode > m_colourTextureNodes[3]; // +0x98
    SlResPtr<SlTexture > m_normalTextures[3]; // +0xB0
    SlResPtr<SlTexture > m_colourTextures[3]; // +0xBC
    unsigned int m_uNormalTextureNodeHash[3]; // +0xC8
    unsigned int m_uColorTextureNodeHash[3]; // +0xD4
    int m_iEffectType; // +0xE0
    float m_fAnimTime; // +0xE4
    float m_fRefractionScale; // +0xE8
    float m_fScrollSpeed; // +0xEC
    float m_fNormalTileScale; // +0xF0
    float m_fUVStretch; // +0xF4
    float m_fRefractionScale2; // +0xF8
    float m_fScrollSpeed2; // +0xFC
    float m_fNormalTileScale2; // +0x100
    float m_fUVStretch2; // +0x104
    float m_fRefractionScale3; // +0x108
    float m_fScrollSpeed3; // +0x10C
    float m_fNormalTileScale3; // +0x110
    float m_fUVStretch3; // +0x114
    float m_fCentreFadeAlphaMin; // +0x118
    float m_fCentreFadeAlphaMax; // +0x11C
    float m_fCentreFadeDistMin; // +0x120
    float m_fCentreFadeDistMax; // +0x124
    float m_fVerticalFadeAlphaMin; // +0x128
    float m_fVerticalFadeAlphaMax; // +0x12C
    float m_fVerticalFadeDistMin; // +0x130
    float m_fVerticalFadeDistMax; // +0x134
    float m_fRampUpStartFraction; // +0x138
    float m_fRampUpEndFraction; // +0x13C
    float m_fBasaltFadeEndFraction; // +0x140
    float m_fLavaFadeEndFraction; // +0x144
    float m_fMaxTexcoordStretch; // +0x148
    float m_fMaxTexcoordScroll; // +0x14C
    SlSimdMath::SlVector4 m_lavaParams; // +0x150
    SlSimdMath::SlVector4 m_tintColour; // +0x160
};

#include "SeCore/Common/SeManagerBase.h"

class ASNDefinitionScreenFadeNode;
class ScreenPortalDefNode;
class SlMaterial2;
class SlRenderContext;

class ScreenSplashManager : public SeManagerBase
{
public:
    virtual ~ScreenSplashManager(); // 0x00656130
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00653220
    virtual int OnCreateObjects() override; // 0x00659800
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00654870
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00654870
    virtual SeManagerBase * GetManager() const override; // 0x006548B0
    virtual int GetManagerListVisible() override; // 0x00654880
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00654890
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x006548A0
    virtual void OnDeleteObjects() override; // 0x00656170
    virtual void Close(); // 0x00654A40

    static SE_RTTI m_SE_RTTI;  // 0x00EB5010
    static ScreenSplashManager *ms_pSE_RTTI_SINGLETON;  // 0x00E9A3F4

    void DeleteFadeObject();  // 0x00653390
    void DeleteSplashObject();  // 0x00654060
    void CreateFadeObject();  // 0x00654070
    void DeleteScreenPortalObject();  // 0x00654090
    ScreenSplashManager();  // 0x006547D0 [file-fp]
    // ~ScreenSplashManager();  // 0x006548D0
    void DestroyStaticData(SlRenderContext&, void*);  // 0x00654B50 [file-fp]
    void CreateSplashObject();  // 0x00656190
    void CreateScreenPortalObject();  // 0x00656270
    void CreateStaticData(SlRenderContext&, void*);  // 0x00659400

    SePtr<ScreenSplashDefNode > m_splashDefinition; // +0xD0
    SePtr<ASNDefinitionScreenFadeNode > m_fadeDefinition; // +0xD8
    SlResPtr<SlMaterial2 > m_splashMaterial; // +0xE0
    SlResPtr<SlMaterial2 > m_fadeMaterial; // +0xE4
    SePtr<ScreenPortalDefNode > m_portalDefinition; // +0xE8
    SlResPtr<SlMaterial2 > m_portalMaterial; // +0xF0
};

#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlSceneRef.h"
#include "SlSceneManager/Common/SlSceneRtti.h"
#include "SlSceneManager/Common/SlSceneTask.h"

class ScreenSplashSgNode;
class SeWindowNode;
class SlPrimitive;
class SlSceneManager;
class SlSceneTonalBloomColourGradingTask;
class SlSecondPassTask;

class ScreenSplashRenderTask : public SlSceneTask
{
public:
    virtual ~ScreenSplashRenderTask(); // 0x00656BA0
    virtual int Id() const override; // 0x00655A20
    virtual int Is(unsigned int) override; // 0x00655A50
    virtual void Process(SlRenderContext&, SlSceneManager*); // 0x00656BE0
    virtual void Process2(SlRenderContext&, SlSceneManager*); // 0x00656DA0

    void Render(SlRenderContext &, const SlResPtr<SlTexture > &);  // 0x00653BC0
    static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }  // inline
    void Destroy(SlRenderContext&);  // Declares Destroy.

    // Render(SlRenderContext&, const SlResPtr<SlTexture>&);  // 0x00653BC0 [scored]
    ScreenSplashRenderTask();  // 0x00655980
    // ~ScreenSplashRenderTask();  // 0x00655AC0
    void Init(SlRenderContext&, ScreenSplashSgNode*, const SePtr<SeWindowNode >&);  // 0x00655BE0

    ScreenSplashSgNode * m_pOwner; // +0x108
    SePtr<SeWindowNode > m_pWindow; // +0x10C
    SlResPtr<SlPrimitive > m_pQuad; // +0x114
    SlSceneRef<SlSecondPassTask > m_pSecondPass; // +0x118
    SlSceneRef<SlSceneTonalBloomColourGradingTask > m_pToneMapping; // +0x11C
    int m_unchanged; // +0x120
};

#include "Libraries/Race/Source/ScreenSplashParams.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"

class SeManagerBase;

class ScreenSplashSgNode : public SeInstanceNode
{
public:
    // Guessed: the names (behaviour). The splash phase, in m_phase: Off hides it; a water splash fades in (In, or
    // ForcedIn when started forced, which also sets the tint), Holds until its anim time and fades Out; a lava
    // splash shows in ForcedIn until its anim time.
    enum
    {
        kPhase_Off = 0,
        kPhase_ForcedIn = 1,
        kPhase_In = 2,
        kPhase_Hold = 3,
        kPhase_Out = 4
    };

    virtual ~ScreenSplashSgNode(); // 0x00655340
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0079C370
    virtual int OnCreate() override; // 0x00687920
    virtual int OnScheduledForDeletion() override; // 0x006899D0
    virtual void OnUpdate() override; // 0x00655380
    virtual int OnReset() override; // 0x00653240
    virtual void OnTrigger() override; // 0x00654410
    virtual int OnCreatedObjectFromFile() override; // 0x0052CCC0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x006543B0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x006543B0
    virtual SeManagerBase * GetManager() const override; // 0x006543F0
    virtual int GetManagerListVisible() override; // 0x006543C0
    virtual unsigned int GetMetaFileSerialise() const override; // 0x006543D0
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x006543E0

    void SetMaterial(SlRenderContext &, const SlResPtr<SlTexture > &);  // 0x00653790
    static SE_RTTI m_SE_RTTI;  // 0x00EA1670
    void OnDeleteTask(SlRenderContext&, void*);  // Declares OnDeleteTask.

    void UpdateEnableTask(SlRenderContext&, void*);  // 0x006532D0
    void DisableTask(SlRenderContext&, void*);  // 0x00653310
    void Trigger(bool);  // 0x006533A0
    // SetMaterial(SlRenderContext&, const SlResPtr<SlTexture>&);  // 0x00653790
    ScreenSplashSgNode();  // 0x00654370
    // ~ScreenSplashSgNode();  // 0x00654420
    void CreateTasks(SlRenderContext&, void*);  // 0x00656AA0
    void SetViewPort(unsigned int);  // 0x00659350

    SlSceneRef<ScreenSplashRenderTask > m_renderTask; // +0x80
    SePtr<SeWindowNode > m_window; // +0x84
    float m_animTime; // +0x8C
    float m_clock; // +0x90
    bool m_showing; // +0x94
    ScreenSplashParams m_params; // +0x98
    ScreenSplashParams m_renderParams; // +0xE0
    int m_phase; // +0x128
};

class SlSecondPassTask : public SlSceneTask
{
public:
    virtual ~SlSecondPassTask(); // 0x00653E60
    virtual int Id() const override; // 0x00653C30
    virtual int Is(unsigned int) override; // 0x00653C60
    virtual void Process(SlRenderContext&, SlSceneManager*); // 0x00653CE0

    SlSecondPassTask();
    void SetTask(SlRenderContext &, SlSceneRef<SlSceneTask >);
    static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }  // inline

    // ~SlSecondPassTask();  // 0x00653CF0
    // SetTask(SlRenderContext&, SlSceneRef<SlSceneTask>);  // 0x00653D90

    SlSceneRef<SlSceneTask > m_task; // +0x108
};
