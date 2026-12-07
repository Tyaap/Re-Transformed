#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class SeDefinitionSplineNode : public SeDefinitionTransformNode
{
public:
    virtual ~SeDefinitionSplineNode(); // 0x00403290
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0056F590
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00403230
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00403230
    virtual SeManagerBase * GetManager() const override; // 0x00403240
    virtual int GetManagerListVisible() override; // 0x00403260
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00403270
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00403280
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x005724E0
    virtual void InstanceDataAndHeirarchy(SeInstanceNode*, SeInstanceNode*, unsigned int) override; // 0x005729D0

    SeDefinitionSplineNode() { m_splineFlags = 0; }
    static SE_RTTI m_SE_RTTI;  // 0x00EAF0F8

    unsigned int m_splineFlags; // +0xD0
};

#include "SeUtils/Common/SeSpline_Attributes.h"

// base SeSplinePoint at +0xD0
class SeDefinitionSplinePoint : public SeDefinitionTransformNode, public SeSplinePoint
{
public:
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0056F550
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00403070
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00403070
    virtual SeManagerBase * GetManager() const override; // 0x00403080
    virtual int GetManagerListVisible() override; // 0x004030A0
    virtual unsigned int GetMetaFileSerialise() const override; // 0x004030B0
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x004030C0
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x00572400
    virtual void InstanceDataAndHeirarchy(SeInstanceNode*, SeInstanceNode*, unsigned int) override; // 0x005706F0

    static SE_RTTI m_SE_RTTI;  // 0x00EAD938

    // a point at the origin in the world's axes
    SeDefinitionSplinePoint()  // 0x004030D0
    {
        static const __m128 position = { 0.0f, 0.0f, 0.0f, 1.0f };
        static const __m128 normal = { 0.0f, 1.0f, 0.0f, 0.0f };
        static const __m128 tangent = { 0.0f, 0.0f, 1.0f, 0.0f };
        static const __m128 bitangent = { 1.0f, 0.0f, 0.0f, 0.0f };
        SlSimdMath::SlVec(position).Store(m_position);
        SlSimdMath::SlVec(normal).Store(m_normal);
        SlSimdMath::SlVec(tangent).Store(m_tangent);
        SlSimdMath::SlVec(bitangent).Store(m_bitangent);
        SlSimdMath::SlVec(tangent).Store(m_tangentH);
        m_roll = 0.0f;
    }
};

#include "SeCore/Common/Se_TDataArray.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeTArray.h"

class SeInstanceSplinePoint;
class SeManagerBase;
class SeMessageBase;
namespace SlSimdMath { class SlVector4; }

// Base class given by hand (docs/Overrides.csv).
class SeInstanceSplineNode : public SeInstanceTransformNode
{
public:
    float GetSplineFrame(float, SlSimdMath::SlMatrix4 &, const Se_TDataArray<float> *) const;
    SE_RTTI *GetSE_RTTI() const;
    SeManagerBase *GetManager() const;
    int GetManagerListVisible();
    unsigned int GetMetaFileSerialise() const;
    void SetMetaFileSerialise(unsigned int);
    float GetArcLength(int, const Se_TDataArray<float> &) const;
    void ReCachePointFrames(const Se_TPointerArray<SeInstanceSplinePoint > &);
    float CacheArcLengths(Se_TDataArray<float>&) const;
    float CatmullRomSplineParameterFromArcLength(float, float, Se_TDataArray<float>&) const;
    int GetSegmentCount() const;
    float GetSplineLength() const;
    virtual ~SeInstanceSplineNode();
    SE_RTTI *GetSE_RTTIPtr() const;
    static SE_RTTI m_SE_RTTI;  // 0x00EA2250
    int OnCreatedObjectFromFile();  // 0x0056F1F0
    void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x0056F670
    void OnMessage(SeMessageBase*);  // 0x0056FB20
    // GetSegmentCount() const;  // 0x0056FC90
    SlSimdMath::SlVector4 GetSplinePos(float, SlSimdMath::SlVector4*) const;  // 0x0056FCB0 [callgraph3]
    // GetSplineLength() const;  // 0x0056FF30
    // CatmullRomSplineParameterFromArcLength(float, float, Se_TDataArray<float>&) const;  // 0x00570100
    // GetArcLength(int, const Se_TDataArray<float>&) const;  // 0x00570690
    SeInstanceSplineNode();  // 0x005707D0
    // GetSE_RTTI() const;  // 0x00570830
    // GetManager() const;  // 0x00570840
    // GetManagerListVisible();  // 0x00570860
    // GetMetaFileSerialise() const;  // 0x00570870
    // SetMetaFileSerialise(unsigned int);  // 0x00570880
    // ~SeInstanceSplineNode();  // 0x00570890
    // GetSplineFrame(float, SlSimdMath::SlMatrix4&, const Se_TDataArray<float>*) const;  // 0x00570930
    // CacheArcLengths(Se_TDataArray<float>&) const;  // 0x005716B0
    // ~SeInstanceSplineNode();  // 0x005725C0
    // ReCachePointFrames(const Se_TPointerArray<SeInstanceSplinePoint>&);  // 0x00572600
    void NotifySplinePointDirty(SeInstanceSplinePoint*);  // 0x00572740
    void OnChildRemoveFromGraph(const SePtr<SeNodeBase >&);  // 0x00572C40 [callers2]

    Se_TDataArray<SlSimdMath::SlMatrix4> m_frames; // +0x160
    char m_unknown178[0x8];
    unsigned int m_splineFlags; // +0x180
    unsigned int m_debugColour; // +0x184
};

// base SeSplinePoint at +0x160
class SeInstanceSplinePoint : public SeInstanceTransformNode, public SeSplinePoint
{
public:
    virtual ~SeInstanceSplinePoint(); // 0x004031F0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0056F570
    virtual int OnCreatedObjectFromFile() override; // 0x0052CCC0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00403130
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00403130
    virtual SeManagerBase * GetManager() const override; // 0x00403140
    virtual int GetManagerListVisible() override; // 0x00403160
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00403170
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00403180
    virtual void OnAddedToGraph() override; // 0x00572960

    static SE_RTTI m_SE_RTTI;  // 0x00EBA340

    // the same frame as the definition point (original 0x0040319A-0x004031D9)
    SeInstanceSplinePoint()  // 0x00403190
    {
        static const __m128 position = { 0.0f, 0.0f, 0.0f, 1.0f };
        static const __m128 normal = { 0.0f, 1.0f, 0.0f, 0.0f };
        static const __m128 tangent = { 0.0f, 0.0f, 1.0f, 0.0f };
        static const __m128 bitangent = { 1.0f, 0.0f, 0.0f, 0.0f };
        SlSimdMath::SlVec(position).Store(m_position);
        SlSimdMath::SlVec(normal).Store(m_normal);
        SlSimdMath::SlVec(tangent).Store(m_tangent);
        SlSimdMath::SlVec(bitangent).Store(m_bitangent);
        SlSimdMath::SlVec(tangent).Store(m_tangentH);
        m_roll = 0.0f;
    }
};
