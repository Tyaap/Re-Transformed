#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeTransform.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class SeDefinitionNodeVapourTrail : public SeDefinitionTransformNode
{
public:
    virtual ~SeDefinitionNodeVapourTrail(); // 0x0069E380
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0069E100
    virtual int OnCreate() override; // 0x00666620
    virtual void OnDelete() { SeDefinitionTransformNode::OnDelete(); } // 0x0069E110
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x0069E0C0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x0069E0C0
    virtual SeManagerBase * GetManager() const override; // 0x0069E360
    virtual int GetManagerListVisible() override; // 0x0069E0D0
    virtual unsigned int GetMetaFileSerialise() const override; // 0x0069E0E0
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x0069E0F0
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x006A0690

    static SE_RTTI m_SE_RTTI;  // 0x00EBA5A0
    void OnCreateTask(SlRenderContext&, void*);

    SeDefinitionNodeVapourTrail();  // 0x0069E0A0
};

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

namespace SlSimdMath { class SlVector4; }

class VapourTrailPoints
{
public:
    VapourTrailPoints() { for (int i = 0; i < 20; ++i) { SlSimdMath::SlVec(g_SlVector4_Zero).Store(m_positions[i]); m_pairs[i * 2] = 0.0f; m_pairs[i * 2 + 1] = 0.0f; } }
    void SetPosition(unsigned int, const SlSimdMath::SlVector4&);  // 0x0069E220
    void GetPosition(SlSimdMath::SlVector4*, unsigned int) const;  // 0x0069E250
    float * GetFirst(unsigned int);  // 0x0069E290
    float * GetSecond(unsigned int);  // 0x0069E2B0

    SlSimdMath::SlVector4 m_positions[20]; // +0x0
    float m_pairs[40]; // +0x140
};

#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlSceneRef.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SlCore/Common/SlColour.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlRender/Common/SlTexture.h"
#include "SeParticle/Common/SeParticleReference.h"
#include "SlRender/Common/SlMaterial2.h"

class Racer;
class SeManagerBase;
class VapourTrailParams;

class SeInstanceNodeVapourTrail : public SeInstanceTransformNode
{
public:
    virtual ~SeInstanceNodeVapourTrail(); // 0x006A0770
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0069E120
    virtual int OnCreate() override; // 0x00665DB0
    virtual int OnCreateObjects() override; // 0x0069FCF0
    virtual int OnScheduledForDeletion() override; // 0x006A07B0
    virtual void OnPostUpdate() override; // 0x006A08E0
    virtual int OnCreatedObjectFromFile() override; // 0x0052CCC0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x006A01A0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x006A01A0
    virtual SeManagerBase * GetManager() const override; // 0x006A01E0
    virtual int GetManagerListVisible() override; // 0x006A01B0
    virtual unsigned int GetMetaFileSerialise() const override; // 0x006A01C0
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x006A01D0
    virtual void OnRemovedFromGraph() override; // 0x006A0340
    virtual void OnAddedToGraph() override; // 0x006A0360
    virtual SlSceneRef<SlSceneObject > GetSlSceneObject() override; // 0x006A0200
    virtual void OnSceneManager_Task(SlRenderContext&, const SlSimdMath::SlMatrix4&, unsigned int) override; // 0x006A15C0
    virtual void OnUpdatedWorldMatrix() override; // 0x006A0320
    virtual bool IsLoading() { return false; } // 0x0045FC10
    virtual void Init(); // 0x006A08C0
    virtual void Destroy(); // 0x0069E1D0
    // overloads: declared in reverse of their slot order, which is how MSVC lays them out
    virtual void Start(); // 0x0069E1F0
    virtual void Start(float); // 0x0069FE80
    virtual void Stop(); // 0x0069FF10
    virtual void Render(); // 0x0075B850
    virtual void Respot(); // 0x0069F7E0
    // overloads: declared in reverse of their slot order, which is how MSVC lays them out
    virtual void Attach(SeInstanceTransformNode*, SeInstanceTransformNode*, SlSimdMath::SlVector4*); // 0x0069E400
    virtual void Attach(SeInstanceTransformNode*, const SlSimdMath::SlVector4&); // 0x0069E130

    void OnUpdatedWorldMatrixTask(SlRenderContext&, void*);
    void SetRenderBuffer(SlRenderContext&, void*);
    static SE_RTTI m_SE_RTTI;  // 0x00EB4430
    static unsigned int DefaultTextureHash;  // 0x00BC8EDC

    void IncNodes();  // 0x0069E160
    float GetTextureUAt(float);  // 0x0069E1A0
    // SetRenderBuffer(SlRenderContext&, void*);  // 0x0069E210
    // OnUpdatedWorldMatrixTask(SlRenderContext&, void*);  // 0x0069E3C0
    void AddSpiral(SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&);  // 0x0069E440
    bool GetLocatorPos(SlSimdMath::SlVector4&, SlSimdMath::SlVector4&);  // 0x0069E820
    void Decay(float);  // 0x0069E8D0
    void CopyPointsToBuffer();  // 0x0069EAE0
    void InsertVerts(SlSimdMath::SlVector4&, SlSimdMath::SlVector4&, SlSimdMath::SlVector4&, float, float, float);  // 0x0069EE90
    bool SubdivideSegmentNearPlane(int, SlSimdMath::SlVector4&, SlSimdMath::SlVector4&);  // 0x0069F080
    bool SubdivideSegmentStart(int, SlSimdMath::SlVector4&, SlSimdMath::SlVector4&);  // 0x0069F3F0
    unsigned int SubdivideSegmentStartTail();  // 0x0069F64C
    void AddVertPair(int, SlSimdMath::SlVector4&, SlSimdMath::SlVector4&);  // 0x0069F690
    void SetMaterial(const char*);  // 0x0069F8B0 [file-fp]
    void SetTexture(const char*);  // 0x0069F8E0
    void SetParams(const VapourTrailParams&);  // 0x0069F910
    void OnAddToSceneManagerTask(SlRenderContext&, void*);  // 0x0069FA70
    void OnRemoveFromSceneManagerTask(SlRenderContext&, void*);  // 0x0069FB40
    void GenerateVerts(SlRenderContext&);  // 0x0069FBF0
    SeInstanceNodeVapourTrail();  // 0x0069FF60
    void OnScheduledForDeletionTask(SlRenderContext&, void*);  // 0x006A0380 [file-fp]
    void FindTex();  // 0x006A07D0
    void CreateLocalMaterial(SlRenderContext&);  // 0x006A0C60
    void RenderTask(SlRenderContext&);  // 0x006A10D0

    SlSimdMath::SlVector4 m_offset; // +0x160
    char m_unknown170[0x10];
    int m_emitting; // +0x180
    unsigned int m_unknown184; // +0x184
    float m_lingerTime; // +0x188
    Racer * m_pRacer; // +0x18C
    SlSceneRef<SeSceneManagerTask > m_sceneTask; // +0x190
    unsigned int m_ringWrite; // +0x194
    unsigned int m_ringCount; // +0x198
    float m_time; // +0x19C
    float m_lastPointTime; // +0x1A0
    float m_pointInterval; // +0x1A4
    float m_segmentLength; // +0x1A8
    float m_minSpeed; // +0x1AC
    float m_maxSpeed; // +0x1B0
    float m_fadeTime; // +0x1B4
    float m_fadeStart; // +0x1B8
    float m_fadeEnd; // +0x1BC
    float m_fadeDuration; // +0x1C0
    float m_startTime; // +0x1C4
    float m_trailParam3C; // +0x1C8
    float m_age; // +0x1CC
    float m_length; // +0x1D0
    float m_textureLength; // +0x1D4
    float m_textureScale; // +0x1D8
    float m_widthScale; // +0x1DC
    VapourTrailPoints m_points; // +0x1E0
    VapourTrailPoints m_pointBuffers[2]; // +0x3C0
    unsigned int m_writeBuffer; // +0x780
    unsigned int m_buffer; // +0x784
    unsigned int m_colour; // +0x788
    SlSimdMath::SlVector4 m_lastPoint; // +0x790
    SlSimdMath::SlVector4 m_currentPoint; // +0x7A0
    SlSimdMath::SlVector4 m_lastNormal; // +0x7B0
    SlSimdMath::SlVector4 m_verts[80]; // +0x7C0
    SlColour<0, 1, 2, 3> m_vertColours[80]; // +0xCC0
    unsigned int m_pointCounts[2]; // +0xE00
    unsigned int m_vertCount; // +0xE08
    SeInstanceTransformNode * m_pAttachNode; // +0xE0C
    SeInstanceTransformNode * m_pSecondNode; // +0xE10
    unsigned int m_textureHash; // +0xE14
    unsigned int m_materialHash; // +0xE18
    int m_mode; // +0xE1C
    SlResPtr<SlMaterial2> m_pMaterial; // +0xE20
    SlResPtr<SlTexture > m_pTexture; // +0xE24
    SlSimdMath::SlVector4 m_spiralOffset; // +0xE30
    float m_spiralAngle; // +0xE40
    float m_spiralSpeed; // +0xE44
    float m_spiralScale; // +0xE48
    float m_trailParam30; // +0xE4C
    int m_destroyed; // +0xE50
    int m_defaultMaterial; // +0xE54
};
