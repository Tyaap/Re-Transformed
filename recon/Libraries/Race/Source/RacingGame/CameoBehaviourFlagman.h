#pragma once
#include "SlMaths/Common/SlMatrix4.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "CameoBehaviourBase.h"

class Racer;
class SeInstanceAnimationStreamNode;
namespace SlSimdMath { class SlVector4; }

class CameoBehaviourFlagman : public CameoBehaviourBase
{
public:
	virtual ~CameoBehaviourFlagman(); // 0x00758C40
	virtual void OnEnter() override; // 0x00758DC0
	virtual void OnUpdate() override; // 0x007598E0
	virtual void OnExit() override; // 0x0075B850
	virtual void Reset() override; // 0x00759600

	float CosineInterpolate(float a, float b, float t);  // 0x00758A90
	void PlayFlagManAnimation(int state, unsigned int start);  // 0x00758AE0
	void SetWaveFlag();  // 0x00758B10
	void WaveFinisher();  // 0x00758B60
	float GetFloatHeight();  // 0x00758BB0
	float UpdateStateTime();  // 0x00758CE0
	int IsAnimPlaying(int state);  // 0x00758D40
	void UpdateFloatyBob();  // 0x00759080
	void UpdateScailing();  // 0x007592A0
	void EnsureNoRotationOnModel();  // 0x00759790
	CameoBehaviourFlagman();  // 0x00759870
	void SetMoveToStartLine(float time);  // 0x00759CE0
	void SetFlagManForFinish(Racer* racer);  // 0x0075A010

	NavRacingLineTracker m_tracker; // +0x430
	int m_state; // +0x600
	int m_nextState; // +0x604
	int m_animSet; // +0x608
	SeInstanceAnimationStreamNode* m_anims[8]; // +0x60C
	Racer* m_pRacer; // +0x62C
	int m_racerOnNearSide; // +0x630
	SlSimdMath::SlVector4 m_moveFrom; // +0x640
	SlSimdMath::SlVector4 m_moveTo; // +0x650
	float m_timer; // +0x660
	float m_elapsed; // +0x664
	int m_faceRacer; // +0x668
	int m_bobEnabled; // +0x66C
	SlSimdMath::SlMatrix4 m_matrix; // +0x670
	float m_scale; // +0x6B0
	int m_waveCount; // +0x6B4
	int m_onFinalLap; // +0x6B8
};
