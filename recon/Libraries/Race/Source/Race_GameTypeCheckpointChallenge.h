#pragma once
#include "CheckpointChallengeTypes.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlQuickRand32.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeTrackBase.h"

class RacePosition;
class SeDefinitionNode;
class SlXMLAttribute;

class Race_GameTypeCheckpointChallenge : public Race_GameTypeTrackBase
{
public:
    virtual ~Race_GameTypeCheckpointChallenge(); // 0x0076D710
    virtual void Init() override; // 0x0078FAD0
    virtual void LoadedInit() override; // 0x0077AE30
    virtual void Reset() override; // 0x0076CFC0
    virtual void UpdateCurrentPositions(RacePosition*) override; // 0x007984F0
    virtual void UpdateGameOverCheck() override; // 0x0076CE40
    virtual int EnableGameNodes(unsigned int) override; // 0x0076CC20
    virtual void RaceEventInterface(int, int, int, void*) override; // 0x0076CF10
    virtual void OnNetMessage_RaceModeEvent(int, int, int, int) override; // 0x0076DBB0
    virtual void ModeUpdate(float) override; // 0x0076CF70

    static void SerialiseModeXmlData(SlXMLAttribute*, unsigned int);  // 0x0076CBD0
    void AnswerMessage(int, int, void*);  // 0x0076CC50
    void QuestionMessage(int, int, void*);  // 0x0076CCA0
    void PlayerAddScore(unsigned int, int);  // 0x0076CCF0 [file-fp]
    void ResetScores();  // 0x0076CD40
    void GenerateQuestion(SeInstanceTransformNode*);  // 0x0076D110
    void HideItems();  // 0x0076D200
    // ~Race_GameTypeCheckpointChallenge();  // 0x0076D2D0
    void SetAnswer(int, int);  // 0x0076D380
    Race_GameTypeCheckpointChallenge();  // 0x0076D680
    void CreateAnswerItem(unsigned int, SeDefinitionNode*, const SlSimdMath::SlMatrix4&, int);  // 0x0076D750
    void CreateAnswerItems(SeInstanceTransformNode*);  // 0x0076D9E0
    void SetQuestion(int, int);  // 0x0076DAE0

    char m_started; // +0x120
    CheckpointChallengeItem m_items[8]; // +0x130
    CheckpointChallengePlayer m_players[8]; // +0x430
    float m_clock; // +0x510
    char m_nodesEnabled; // +0x514
    char m_pad515[0x3];
    unsigned char m_questionActive; // +0x518
    int m_answers[3]; // +0x51C
    int m_first; // +0x528
    int m_second; // +0x52C
    unsigned int m_correctIndex; // +0x530
    int m_result; // +0x534
    SlQuickRand32 m_random; // +0x538
};
