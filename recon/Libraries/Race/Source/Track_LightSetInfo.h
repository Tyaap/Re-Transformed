#pragma once
#include "SeCore/Common/SePtr.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

class SeNodeBase;
class SeWindowNode;
class SlRenderContext;
namespace SlSimdMath { class SlVector4; }

class BlendItem
{
public:
    // Guessed: the names (the Blend_* each kind calls). What the item blends, in m_kind (GetType: lights by their
    // type, fog, the tone mapper, a shadow, or None); 8 (ResetLightBlendVisible) has no producer and no name.
    enum
    {
        kKind_None = 0,
        kKind_PointLight = 1,
        kKind_Fog = 2,
        kKind_ToneMapper = 3,
        kKind_AmbientLight = 4,
        kKind_SpotLight = 5,
        kKind_DirectionLight = 6,
        kKind_Shadow = 7
    };

    void Blend_Fog(SlRenderContext& context, float t);  // in line at every PC site, no copy
    void Blend_Shadow(SlRenderContext& context, float t, SeWindowNode* window);  // in line at every PC site, no copy
    void Blend(SlRenderContext& context, float t, SeWindowNode* window);  // in line at every PC site, no copy
    static int GetType(SeNodeBase*, SeNodeBase*, SeNodeBase*);  // 0x00862530
    void Blend_AmbientLight(SlRenderContext&, float);  // 0x008626E0
    void ResetLightBlendVisible();  // 0x00862D50 [scored]
    void Init(SeNodeBase*, SeNodeBase*, SeNodeBase*, int);  // 0x00862EF0
    void Blend_ToneMapper(SlRenderContext&, float, SeWindowNode*);  // 0x00863560
    void Blend_PointLight(SlRenderContext&, float);  // 0x00863820
    void Blend_SpotLight(SlRenderContext&, float);  // 0x008638E0
    void Blend_DirectionLight(SlRenderContext&, float);  // 0x00863C50
    ~BlendItem();  // 0x008644E0

    SlSimdMath::SlVector4 m_fromRotation; // +0x0
    SlSimdMath::SlVector4 m_toRotation; // +0x10
    SePtr<SeNodeBase > m_pFrom; // +0x20
    SePtr<SeNodeBase > m_pTo; // +0x28
    SePtr<SeNodeBase > m_pShown; // +0x30
    int m_kind; // +0x38
};

#include "Libraries/Race/Source/RacingGame/LightSetClasses.h"
#include "SlPhysics/Common/Shared/SlCollisionWorldClasses.h"
#include "SeCore/Common/SeBaseClass.h"
#include "SeCore/Common/SeCallback.h"

class Racer;
class SeGraphNode;

struct LightSetInfo : public SeBaseClass
{
public:
    virtual ~LightSetInfo(); // 0x00867040
    virtual void OnSeCallback(SeCallback, void*); // 0x00864E70

    void Attach_Task(SlRenderContext &, void *);
    void EnableFolderForWindow(SeWindowNode* window, SeGraphNode* folder, FolderSetFlags* flags);

    int FindLightSetEndMarker(LightSet*, LightSet*, unsigned int);  // 0x00862250
    void FirstTimeInit();  // 0x00862310
    bool FindTransitionAt(const LightSetData*, float, unsigned int*, unsigned int*);  // 0x008623A0
    void DisableFolderForWindow(SeWindowNode*, SeGraphNode*, FolderSetFlags*);  // 0x00862A90
    void SwitchSet(SeWindowNode*, unsigned int, LightSetData*, bool, bool);  // 0x00862BA0
    void ResetLightBlendVisible();  // 0x008649E0
    void BlendWindow(SlRenderContext&, SeWindowNode*);  // 0x00864DD0
    void FlushTransitions();  // 0x00865210
    bool ForceLightSet(unsigned int, SePtr<SeNodeBase >&, int, int, const char*);  // 0x00865740
    void UpdateLightSetAnims(float, SePtr<SeNodeBase >&, int, int, const char*);  // 0x008659C0
    void BuildBlendInfo(TrackTransitionPair*);  // 0x00865B90
    void InitLightSetAnims();  // 0x008664F0
    void Update(Racer*);  // 0x00866D60
    LightSetInfo();  // 0x00866EE0
    void DestructorBody();  // 0x00866FA0

    unsigned int m_unknown4; // +0x4
    int m_attached; // +0x8
    int m_ready; // +0xC
    LightSetData m_transitions[2]; // +0x10
    ::std::map<SeWindowNode *, TrackTransitionPairInfo> m_windows[2]; // +0x30
    SlMutex m_lock; // +0x50
    char m_unknown6C[0x14]; // up to the class size 0x80
};

extern LightSetInfo g_LightSetInfo;                                       // 0x00C52868 (descriptive name)

#include "SlCore/Common/SlStringT.h"
#include "SeCore/Common/Se_TDataArray.h"

class TrackTransitionPair
{
public:
    // operator=(const TrackTransitionPair&);  // 0x008629F0
    void Flush();  // 0x00864110
    void Blend(SlRenderContext&, SeWindowNode*, float);  // 0x00864560
    TrackTransitionPair();  // 0x00865010
    ~TrackTransitionPair();  // 0x00865080
    TrackTransitionPair(const TrackTransitionPair&);  // 0x008652C0

    float m_startMarker; // +0x0
    float m_endMarker; // +0x4
    unsigned int m_lap; // +0x8
    SeNodeBase * m_pStartNode; // +0xC
    SeNodeBase * m_pEndNode; // +0x10
    SeGraphNode * m_pFromFolder; // +0x14
    SeGraphNode * m_pToFolder; // +0x18
    SlStringT<char> m_fromSet; // +0x1C
    SlStringT<char> m_toSet; // +0x3C
    FolderSetFlags * m_pFromFlags; // +0x5C
    FolderSetFlags * m_pToFlags; // +0x60
    float m_startDistance; // +0x64
    float m_endDistance; // +0x68
    Se_TDataArray<BlendItem > m_items; // +0x6C
    unsigned int m_unknown84; // +0x84
    unsigned int m_unknown88; // +0x88
};
