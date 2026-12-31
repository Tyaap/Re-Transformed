#pragma once
#include "SeCore/Common/Se_TDataArray.h"
#include "SeCore/Common/SePtr.h"
#include "SlMaths/Common/SlVector4.h"

class DopplerSound;
class SeAudio_Wwise_Listener_InstanceNode;
class SeNodeBase;
namespace SlSimdMath { class SlVector4; }

class DopplerCalcuator
{
public:
	unsigned int GetActive() const;
	void SetSpeedOfSound(float speed);
	void SetSmoothing(float smoothing);  // 0x0080D330
	void SetFrameSkip(int frames);  // 0x0080D340
	void GetListenerPos(SlSimdMath::SlVector4* position);  // 0x0080D350
	void ResetRTPCAll();  // 0x0080D3E0
	void CalcDoppler(float dt);  // 0x0080D420
	void SetActive(int active);  // 0x0080D570
	void Update(float dt);  // 0x0080D580
	void SetListener(SePtr<SeAudio_Wwise_Listener_InstanceNode> listener);  // 0x0080D920
	void Remove(SePtr<SeNodeBase> node);  // 0x0080D980
	void RemoveAll();  // 0x0080DCE0
	void Add(SePtr<SeNodeBase> node);  // 0x0080DF60
	DopplerCalcuator();  // 0x0080E2C0
	~DopplerCalcuator();  // 0x0080E380

	int m_active; // +0x0
	Se_TDataArray<DopplerSound> m_sounds; // +0x4
	char m_unknown1C[0x8];
	SePtr<SeAudio_Wwise_Listener_InstanceNode> m_listener; // +0x24
	SlSimdMath::SlVector4 m_unknown30; // +0x30
	int m_frameCounter; // +0x40
	int m_frameSkip; // +0x44
	float m_speedOfSound; // +0x48
	float m_smoothing; // +0x4C
	float m_riseRate; // +0x50
	float m_fallRate; // +0x54
	float m_fastChangeThreshold; // +0x58
	float m_fastRiseRate; // +0x5C
	float m_fastFallRate; // +0x60
	static unsigned int m_uDopplerRTCP;  // 0x00C4E7E8
};
