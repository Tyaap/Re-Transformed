#pragma once
#include "Libraries/Race/Source/iSEngAuSimConfig.h"

class iSEngAuSim
{
public:
	typedef iSEngAuSimConfig Config;

	unsigned int computeGear(float position) const;  // 0x008CF9A0
	void computeRpmRanges();  // 0x008CFA10
	float getRpm();  // 0x008CFE40
	iSEngAuSim(const iSEngAuSimConfig* config);  // 0x008CFE60
	void StartShiftPhase(int state, float toRpm, unsigned int ms);  // not in the original
	void UpdateGearbox(float);  // 0x008D01F0
	float EvaluateCurve(float position) const;  // 0x008D0C20
	float computeBaseRpm(float position) const;  // 0x008D0D40
	void Update(float dt, float speed, float drive);  // 0x008D0DC0

	const iSEngAuSimConfig* m_pConfig;
	float m_fEnginePos;
	float m_fCurveMin;
	float m_fCurveMax;
	float m_fRpm;
	float m_fLastRpm;
	float m_fRevDirection;
	float m_fRevDirectionTarget;
	int m_iShiftState;
	bool m_bShiftUp;
	unsigned int m_uLastGear;
	unsigned int m_uShiftMs;
	float m_fShiftTimer;
	float m_fShiftFromRpm;
	float m_fShiftToRpm;
	float m_fShiftRpm;
};
