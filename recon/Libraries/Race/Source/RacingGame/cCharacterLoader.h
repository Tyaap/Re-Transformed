#pragma once
#include "SlCore/Common/SlStringT.h"
#include "SeCore/Common/SePtr.h"
#include "Libraries/Race/Source/ResourceList.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

class SeDefinitionNode;
class SeInstanceAnimationStreamNode;
class SeInstanceTransformNode;
class SeProject;
class SeWindowNode;
namespace SlSimdMath { class SlVector4; }

class cCharacterLoader
{
public:
    enum StateType { StateType_Idle = 0, StateType_WaitBase = 1, StateType_WaitCharacter = 2, StateType_Intro = 3, StateType_Showing = 4, StateType_LoadCharacter = 5, StateType_Outro = 6, StateType_Zoom = 7 };  // the values: Update's steps (see its comment), PerformZoomIn / Out (7); guessed names
    SePtr<SeDefinitionNode > FindDefBySubString(SeProject *, const char *);
    SePtr<SeDefinitionNode > FindDefByTag(SeProject *, const char *);
    void TriggerZoomIn();  // 0x008C73C0
    void TriggerZoomOut();  // 0x008C73D0
    void PerformZoomIn();  // 0x008C73E0
    void PerformZoomOut();  // 0x008C7430
    int IsLoadingFinished();  // 0x008C7480 [scored]
    void GetViewPositionAndRotation(int, SlSimdMath::SlVector4&, float&, float&, float&);  // 0x008C74B0 [file-fp]
    void FinishLoading();  // 0x008C75E0
    void PerformLoad();  // 0x008C7710
    void UnloadCharacter();  // 0x008C7800 [fp-callees]
    void LoadBase();  // 0x008C7860
    cCharacterLoader();  // 0x008C7920
    ~cCharacterLoader();  // 0x008C79D0
    void UnloadCharacterAndHideBase();  // 0x008C7B30 [file-fp]
    void TriggerLoad(unsigned int, unsigned int, unsigned int);  // 0x008C7B70
    void TriggerUnLoad();  // 0x008C7BB0
    // FindDefBySubString(SeProject*, char const*);  // 0x008C7C10
    void SetupBaseWhenLoaded();  // 0x008C7DA0
    void SetupCharacterWhenLoaded();  // 0x008C8150
    void Update();  // 0x008C9140 [callers2]

    StateType m_state; // +0x0
    SePtr<SeInstanceTransformNode > m_character; // +0x4
    SePtr<SeInstanceTransformNode > m_base; // +0xC
    SePtr<SeInstanceAnimationStreamNode > m_idle; // +0x14
    SePtr<SeInstanceAnimationStreamNode > m_intro; // +0x1C
    SePtr<SeInstanceAnimationStreamNode > m_outro; // +0x24
    SlStringT<char> m_fileName; // +0x2C
    SePtr<SeWindowNode > m_window; // +0x4C
    ResourceList m_characterResources; // +0x54
    ResourceList m_baseResources; // +0x58
    unsigned int m_loaded; // +0x5C
    unsigned int m_wanted; // +0x60
    SlSimdMath::SlVector4 m_zoomTo; // +0x70
    SlSimdMath::SlVector4 m_zoomFrom; // +0x80
    float m_zoomTimer; // +0x90
    float m_zoomScaleA; // +0x94
    float m_zoomScaleB; // +0x98
    float m_zoomScaleC; // +0x9C
    int m_extraA; // +0xA0
    int m_extraB; // +0xA4
    bool m_secondary; // +0xA8
    bool m_unknownA9; // +0xA9
    unsigned char m_zoomingIn; // +0xAA
    unsigned char m_zoomingOut; // +0xAB
    int m_loading; // +0xAC
};
