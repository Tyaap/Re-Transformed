#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeTransform.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class SeDefinitionNodeDriftZone : public SeDefinitionTransformNode
{
public:
    virtual ~SeDefinitionNodeDriftZone(); // 0x00665E20
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00665D90
    virtual int OnCreate() override; // 0x00666620
    virtual void OnDelete() override; // 0x0069E110
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00665D50
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00665D50
    virtual SeManagerBase * GetManager() const override; // 0x00665E00
    virtual int GetManagerListVisible() override; // 0x00665D60
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00665D70
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00665D80
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x00666C90

    void OnCreateTask(SlRenderContext&, void*);  // Declares OnCreateTask.
    static SE_RTTI m_SE_RTTI;  // 0x00EB41C0

    SeDefinitionNodeDriftZone();  // 0x00665D30
};

#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlSceneRef.h"
#include "Libraries/Race/Source/RacingGame/DriftZoneVertPair.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SeParticle/Common/SeParticleReference.h"
#include "SlSceneManager/Common/SlResPtr.h"

class SeManagerBase;
namespace SlSimdMath { class SlVector4; }

class SeInstanceNodeDriftZone : public SeInstanceTransformNode
{
public:
    virtual ~SeInstanceNodeDriftZone(); // 0x00666D70
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00665DA0
    virtual int OnCreate() override; // 0x00665DB0
    virtual int OnCreateObjects() override; // 0x00666460
    virtual int OnScheduledForDeletion() override; // 0x00666F30
    virtual void OnPostUpdate() override; // 0x00666ED0
    virtual int OnCreatedObjectFromFile() override; // 0x0052CCC0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00666740
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00666740
    virtual SeManagerBase * GetManager() const override; // 0x00666780
    virtual int GetManagerListVisible() override; // 0x00666750
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00666760
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00666770
    virtual void OnRemovedFromGraph() override; // 0x006668F0
    virtual void OnAddedToGraph() override; // 0x00666910
    virtual SlSceneRef<SlSceneObject > GetSlSceneObject() override; // 0x006667A0
    virtual void OnSceneManager_Task(SlRenderContext&, const SlSimdMath::SlMatrix4&, unsigned int) override; // 0x006675E0
    virtual void OnUpdatedWorldMatrix() override; // 0x006668D0
    virtual bool IsLoading() { return false; } // 0x0045FC10
    virtual void Init(); // 0x00666F50
    virtual void Destroy(); // 0x00666930
    virtual void Start(float); // 0x00665DD0
    virtual void Stop(); // 0x00665DF0
    virtual void Render(); // 0x0075B850

    void OnUpdatedWorldMatrixTask(SlRenderContext&, void*);
    void SetRenderBuffer(SlRenderContext&, void*);
    static SE_RTTI m_SE_RTTI;  // 0x00EB7F98

    // SetRenderBuffer(SlRenderContext&, void*);  // 0x00665DC0
    // OnUpdatedWorldMatrixTask(SlRenderContext&, void*);  // 0x00665E60
    void GenerateVerts(SlRenderContext&, SlSimdMath::SlVector4*, unsigned int*, SlSimdMath::SlVector4*);  // 0x00665EA0
    void OnAddToSceneManagerTask(SlRenderContext&, void*);  // 0x006662E0
    void OnRemoveFromSceneManagerTask(SlRenderContext&, void*);  // 0x006663B0
    SeInstanceNodeDriftZone();  // 0x00666640
    // ~SeInstanceNodeDriftZone();  // 0x006667D0
    void OnScheduledForDeletionTask(SlRenderContext&, void*);  // 0x006669C0
    void FindTex();  // 0x00666DB0
    void RenderTask1(SlRenderContext&);  // 0x00666F60
    void RenderTask(SlRenderContext&);  // 0x00667580

    int m_started; // +0x160
    SlSceneRef<SeSceneManagerTask > m_sceneTask; // +0x164
    float m_unknown168; // +0x168
    float m_unknown16C; // +0x16C
    DriftZoneVertPair m_pairs[100]; // +0x170
    unsigned int m_renderBuffer; // +0x1430
    unsigned int m_renderBuffer1; // +0x1434
    unsigned int m_vertexColour; // +0x1438
    SlSimdMath::SlVector4 m_positions[600]; // +0x1440
    unsigned int m_colours[600]; // +0x39C0
    SlSimdMath::SlVector4 m_texCoords[600]; // +0x4320
    unsigned int m_pairCount; // +0x68A0
    unsigned int m_pairsLeft; // +0x68A4
    unsigned int m_firstPair; // +0x68A8
    unsigned int m_vertexCount; // +0x68AC
    unsigned int m_unknown68B0; // +0x68B0
    SlResPtr<SlTexture > m_pTexture; // +0x68B4
    SlResPtr<SlMaterial2> m_pMaterial; // +0x68B8
    unsigned int m_materialHash; // +0x68BC
};
