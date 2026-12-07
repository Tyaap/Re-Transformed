#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "Libraries/Race/Source/ServiceBase.h"

class Racer;
class WeaponObject;

class RacerLives : public ServiceBase
{
public:
    // Nested type written by hand (Libraries/Race/Source/RacingGame/RacerLives_HeartBeat.inl):
    // One heart's beat over a racer in the battle modes.
    class HeartBeat
    {
    public:
    	float m_value;          // +0x0: the scale the heart is drawn at
    	float m_timer;          // +0x4: time left in this phase
    	// m_phase values; Guessed: the names (from the update: rest, then a short swell and a shrink)
    	enum Phase
    	{
    		Phase_Waiting, Phase_Swelling, Phase_Shrinking
    	};

    	unsigned int m_phase;   // +0x8

    	// at rest, small (inlined into RacerLives' constructor)
    	HeartBeat() : m_value(0.25f), m_timer(0.8f), m_phase(Phase_Waiting) {}

    	void Update(float dt, float panic);     // 0x007BDC10
    };

    virtual ~RacerLives(); // 0x007BEA50
    virtual void InitialiseService(); // 0x007BE290
    virtual void SetServiceObject(void*); // 0x00609E50
    virtual void UpdateService(float); // 0x007BDDD0

    void Damage(float, WeaponObject*, int);  // 0x007BD690 [callgraph2]
    void UpdatePanicStatus();  // 0x007BD790 [scored]
    void RemoveAllHearts();  // 0x007BDF60
    RacerLives();  // 0x007BDFD0
    // ~RacerLives();  // 0x007BE170
    void UpdateTransform();  // 0x007BE520
    void Disable();  // 0x007BE9D0 [file-fp]
    void ShowHearts(unsigned int);  // 0x007BE9E0
    void OnNetMessage_LoseLife();  // 0x007BEA90 [fp-callees]
    void GainLife();  // 0x007BEB90
    void Enable(float);  // 0x007BEBC0

    Racer * m_pRacer; // +0x14
    float m_lifeLossTime; // +0x18
    int m_takesDamage; // +0x1C
    int m_enabled; // +0x20
    SePtr<SeGraphNode > m_hearts[5]; // +0x24
    float m_heartWobble; // +0x4C
    float m_flashTime; // +0x50
    float m_heartTimer; // +0x54
    int m_panicEnabled; // +0x58
    RacerLives::HeartBeat m_heartBeats[5]; // +0x5C
    float m_panic; // +0x98
    float m_heartsRise; // +0x9C
    unsigned int m_numHearts; // +0xA0
    float m_carHeight; // +0xA4
    float m_boatHeight; // +0xA8
    float m_planeHeight; // +0xAC
};
