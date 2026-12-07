#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeTransform.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class JumboMapDefinitionNode : public SeDefinitionTransformNode
{
public:
    virtual ~JumboMapDefinitionNode(); // 0x006680A0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00667760
    virtual int OnReset() override; // 0x0052CCC0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00667700
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00667700
    virtual SeManagerBase * GetManager() const override; // 0x00667710
    virtual int GetManagerListVisible() override; // 0x00667730
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00667740
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00667750
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x006695D0

    static SE_RTTI m_SE_RTTI;  // 0x00EABA58

    JumboMapDefinitionNode();  // 0x006676E0
};

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "SlCore/Common/SlStringT.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlSceneRef.h"

class JumboMapHUD;
class JumboMapSceneTask;
class Racer;
class SeDefinitionTextureNode;
class SeManagerBase;
class SlSceneTask;

class JumboMapInstanceNode : public SeInstanceTransformNode
{
public:
    virtual ~JumboMapInstanceNode(); // 0x00668B20
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00669F50
    virtual int OnCreate() override; // 0x00668250
    virtual int OnScheduledForDeletion() override; // 0x0066A8A0
    virtual void OnRender() override; // 0x006680F0
    virtual void OnUpdate() override; // 0x0066BDA0
    virtual int OnReset() override; // 0x0066A360
    virtual void OnTrigger() override; // 0x006696B0
    virtual int OnCreatedObjectFromFile() override; // 0x006699C0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00668860
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00668860
    virtual SeManagerBase * GetManager() const override; // 0x00668870
    virtual int GetManagerListVisible() override; // 0x00668890
    virtual unsigned int GetMetaFileSerialise() const override; // 0x006688A0
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x006688B0
    virtual void OnAddedToGraph() override; // 0x00667770

    static SlSimdMath::SlMatrix4 m_Origin;
    static SlSimdMath::SlMatrix4 m_MapXForm;
    static SE_RTTI m_SE_RTTI;  // 0x00E9C220
    static SePtr<JumboMapHUD> g_pTheHUD;  // 0x00BC6FB4
    static SlSceneRef<JumboMapSceneTask> g_pTheRenderTask;  // 0x00BC6FBC
    static int m_bNoDRCPlayerMode;  // 0x00BC6F70

    void UpdateOrigin(const SlSimdMath::SlMatrix4&);  // 0x00667780
    void OnWorldEnd();  // 0x006680E0
    void RenderTask_Remove(SlRenderContext&, void*);  // 0x006682E0
    JumboMapInstanceNode();  // 0x00668750
    // ~JumboMapInstanceNode();  // 0x006688C0
    SlResPtr<SlTexture> GetMapTexture();  // 0x00668B60
    void RenderTask_Add(SlRenderContext&, void*);  // 0x006697B0
    void RenderTask_Delete(SlRenderContext&, void*);  // 0x00669920
    void RenderTask_Create(SlRenderContext&, void*);  // 0x0066B980
    void Start(int);  // 0x0066BAD0 [callgraph2]
    void CheckToStart();  // 0x0066BC70 [fp-callees]

    SlStringT<char> m_name1; // +0x160
    SlStringT<char> m_name2; // +0x180
    SlStringT<char> m_name3; // +0x1A0
    SlStringT<char> m_name4; // +0x1C0
    SePtr<SeDefinitionTextureNode > m_mapTexture1; // +0x1E0
    SePtr<SeDefinitionTextureNode > m_mapTexture2; // +0x1E8
    SePtr<SeDefinitionTextureNode > m_mapTexture3; // +0x1F0
    SePtr<SeDefinitionTextureNode > m_mapTexture4; // +0x1F8
    SePtr<SeNodeBase > m_otherNode1; // +0x200
    SePtr<SeNodeBase > m_otherNode2; // +0x208
    SePtr<SeNodeBase > m_otherNode3; // +0x210
    SePtr<SeNodeBase > m_otherNode4; // +0x218
    SlResPtr<SlTexture> m_mapTextureRes1; // +0x220
    SlResPtr<SlTexture> m_mapTextureRes2; // +0x224
    SlResPtr<SlTexture> m_mapTextureRes3; // +0x228
    SlResPtr<SlTexture> m_mapTextureRes4; // +0x22C
    SlSceneRef<SlSceneTask> m_sceneTask; // +0x230
    Racer * m_pRacer; // +0x234
    int m_started; // +0x238
};

#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlMutex.h"
#include "SlSceneManager/Common/SlSceneTask.h"

class SlMaterial2;
class SlRenderContext;
class SlSceneManager;
class SlVertexDeclaration;

class JumboMapSceneTask : public SlSceneTask
{
public:
    // Nested type written by hand (Libraries/Race/Source/RacingGame/JumboMapSceneTask_uv.inl):
    // one texture coordinate of a full-screen quad corner (DrawFullScreenQuad reads four)
    class uv
    {
    public:
    	float u;                                // +0x0
    	float v;                                // +0x4
    };

    virtual ~JumboMapSceneTask(); // 0x0066A7D0
    virtual int Id() const override; // 0x00668E80
    virtual int Is(unsigned int) override; // 0x00668EB0
    virtual void Process(SlRenderContext&, SlSceneManager*); // 0x0066AB10

    void SetMapTexture(SlResPtr<SlTexture>);
    void SetPreviousMapTexture(SlResPtr<SlTexture>);
    SlResPtr<SlTexture> GetMapTexture() const;
    void DrawFullScreenQuad(SlRenderContext &, const SlResPtr<SlTexture> &, const uv *);
    static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }  // inline

    void SetFocusXForm(const SlSimdMath::SlMatrix4&);  // 0x00668040
    // SetMapTexture(SlResPtr<SlTexture>);  // 0x006685A0
    // SetPreviousMapTexture(SlResPtr<SlTexture>);  // 0x00668660
    // GetMapTexture() const;  // 0x00668720
    JumboMapSceneTask();  // 0x00668DA0
    // ~JumboMapSceneTask();  // 0x00668F20
    void Destroy(SlRenderContext&);  // 0x006690E0 [fp-callees]
    // DrawFullScreenQuad(SlRenderContext&, const SlResPtr<SlTexture>&, const JumboMapSceneTask::uv*);  // 0x0066A450
    void Create(SlRenderContext&);  // 0x0066B6F0

    SlMutex m_lock; // +0x108
    SlSimdMath::SlMatrix4 m_focus; // +0x130
    float m_aspect; // +0x170
    float m_fade; // +0x174
    float m_teleportFade; // +0x178  Guessed: the name.
    int m_unknown17C; // +0x17C
    unsigned int m_focusChanged; // +0x180
    SlResPtr<SlTexture> m_target; // +0x184
    SlResPtr<SlMaterial2> m_material; // +0x188
    SlResPtr<SlVertexDeclaration> m_declaration; // +0x18C
    SlResPtr<SlTexture> m_mapTexture; // +0x190
    SlResPtr<SlTexture> m_previousMapTexture; // +0x194
};

#include "SlSceneManager/Common/SlSceneRtti.h"

class JumboMapSceneTaskMini : public JumboMapSceneTask
{
public:
    virtual int Id() const override; // 0x006692C0
    virtual int Is(unsigned int) override; // 0x006692F0
    virtual void Process(SlRenderContext&, SlSceneManager*) override; // 0x0066B1B0

    static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }  // inline
};
