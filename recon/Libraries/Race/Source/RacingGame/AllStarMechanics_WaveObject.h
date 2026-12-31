#pragma once
#include "SlMaths/Common/SlSimd.h"
#include "Race_GameTypeTrackBase.h"
#include "SeSceneGraph/Common/SeTransform.h"

class Race_GameTypeAllStarsMechanic;
namespace SlSimdMath { class SlVector4; }

// Guessed: the names (behaviour). The kind of an All-Stars wave object, in m_type.
enum WaveObject_Type
{
	WaveObject_Type_Grunt = 0,
	WaveObject_Type_Bullet = 1,
	WaveObject_Type_Ghost = 2,
};

class AllStarMechanics_WaveObject : public GameTypeRace_Trigger
{
public:
	// m_hitFlags. Guessed: the name.
	enum
	{
		kHitFlag_SpedUp = 1
	};

	// m_playState: kWaveState_Unused until the pool sets the object up, then kWaveState_Inactive (pooled) or
	// kWaveState_InPlay. Guessed: the names.
	enum
	{
		kWaveState_Unused = 0,
		kWaveState_Inactive = 1,
		kWaveState_InPlay = 2
	};

	// Guessed: the names. The behaviour of a wave object, in m_behaviour (SetBehaviour).
	enum WaveBehavior_States
	{
		kBehaviour_Start = 0,
		kBehaviour_Wait = 1,
		kBehaviour_Attack = 2,
		kBehaviour_Leave = 3,
		kBehaviour_Hit = 4,
		kBehaviour_Done = 5,
		kBehaviour_Inactive = 6
	};
	void SetBehaviour(int behaviour);
	void CheckHitByWeapon();  // 0x0089C320
	SeInstanceTransformNode* GetNode() const { return static_cast<SeInstanceTransformNode*>(m_node.Get()); }
	void FaceTarget(SlSimdMath::SlVector4& target, float, bool away);  // 0x007ABF30
	SlSimdMath::SlVector4 GetMoveTarget(float ahead, float offset, float sway);  // 0x007AC290
	void OnCreate();  // 0x007ACD80
	void Deactivate(float);  // 0x007ACE50
	void FightGrunt(float dt);  // 0x007AD090
	void FightGhost(float dt);  // 0x007AD1A0
	SlSimdMath::SlVector4 MoveToTarget(SlSimdMath::SlVector4& target, float maxStep);  // 0x007AE770
	void MoveBullet(float dt);  // 0x007AE900
	void MoveGhost(float dt);  // 0x007AEA10
	void MoveDaisyFormation(float dt);  // 0x007AEAF0
	void Update_Introduce(float dt);  // 0x007AEB90

	Race_GameTypeAllStarsMechanic* m_pMode; // +0x560
	unsigned int m_place; // +0x564
	int m_hideDelay; // +0x568
	int m_behaviour; // +0x56C
	WaveObject_Type m_type; // +0x570
	float m_timer; // +0x574
	char m_unknown578[0x4];
	int m_unknown57C; // +0x57C
	unsigned int m_hitFlags; // +0x580
	float m_speed; // +0x584
};
