#pragma once
#include "SeCore/Common/SePtr.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "SeSceneGraph/Common/SeGraphNode.h"

class SeInstanceAnimationStreamNode;
class SeInstanceNode;

class AnimSequenceManager
{
public:
    enum StateType { StateType_Start = 0, StateType_Playing = 1, StateType_Exit = 2, StateType_Done = 3 };  // the values: OnEnter / Reset (0), UpdateStart (1 / 2), OnUpdate (2 exits -> 3), the constructor (3); guessed names
    void SetupWinnerCameraAnims();
    bool CreateCameraAnim(unsigned int);
    int StartCameraAnim(unsigned int racer, unsigned int viewport);
    bool SetPodiumTransforms();
    static bool NoWinnerToShow();  // 0x0072D3D0
    void ChooseShownRacers();  // 0x0072D410
    void SetupWinnerVehicles();  // 0x0072D540 [fp-callees]
    void UpdateRacerAnimations();  // 0x0072D5B0 [fp-callees]
    void DisableLosingRacers();  // 0x0072D620 [fp-callees]
    // SetupWinnerCameraAnims();  // 0x0072D6D0
    void ResetSequenceNode(int);  // 0x0072D810
    void SwitchToStream(int);  // 0x0072D850
    void SetupLoserAnimations();  // 0x0072D8B0 [file-fp]
    void SetupWinnerAnimations();  // 0x0072DA10 [scored]
    void SetUpEnginesForPodium();  // 0x0072DB50 [file-fp]
    void SetUpEnginesForRace();  // 0x0072DBC0
    void SetRacerPositions();  // 0x0072DC30
    void Reset();  // 0x0072DD20 [callgraph2]
    // SetPodiumTransforms();  // 0x0072DDB0
    AnimSequenceManager();  // 0x0072DFB0
    void OnEnter();  // 0x0072DFD0
    void OnExit();  // 0x0072E000
    // CreateCameraAnim(unsigned int);  // 0x0072E100
    // StartCameraAnim(unsigned int, unsigned int);  // 0x0072E6A0
    void UpdateStart();  // 0x0072E930 [callers2]
    void OnUpdate();  // 0x0072EAB0

    SePtr<SeInstanceNode > m_camera; // +0x0
    SeInstanceNode * m_pAnimator; // +0x8
    SeInstanceAnimationStreamNode * m_pCurrentStream; // +0xC
    SeInstanceAnimationStreamNode * m_streams[2]; // +0x10
    float m_timer; // +0x18
    int m_streamIndex; // +0x1C
    StateType m_state; // +0x20
    int m_entered; // +0x24
    int m_racers[5]; // +0x28
    SlSimdMath::SlMatrix4 m_podiumTransforms[5]; // +0x40
    int m_mode; // +0x180
    int m_racerCount; // +0x184
    unsigned char m_needsUpdate; // +0x188
};

extern AnimSequenceManager g_AnimSequence;                         // 0x00B79340
