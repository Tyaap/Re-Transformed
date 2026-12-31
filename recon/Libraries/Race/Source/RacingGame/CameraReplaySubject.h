#pragma once
#include "CameraApprovalViewerSubject.h"

class Racer;

class CameraReplaySubject : public SlCameraSubject
{
public:
	virtual void Update(float) override; // 0x008D2180
	virtual void Reset() override; // 0x0075B850

	void SetParameters(bool zoomEnabled, bool roll, bool panButtonEnabled, float deadZone, float minZoom, float maxZoom, float backSpeed, float pitchMin,
		float pitchMax, float turnSpeed, float offsetMin, float offsetMax, float moveSpeed, float rollSpeed);

	CameraReplaySubject(Racer* racer);  // 0x008D2100

	Racer* m_pRacer; // +0x130
	bool m_zoomEnabled; // +0x134
	bool m_roll; // +0x135
	bool m_panButtonEnabled; // +0x136
	float m_deadZone; // +0x138
	float m_minZoom; // +0x13C
	float m_maxZoom; // +0x140
	float m_backSpeed; // +0x144
	float m_pitchMin; // +0x148
	float m_pitchMax; // +0x14C
	float m_turnSpeed; // +0x150
	float m_offsetMin; // +0x154
	float m_offsetMax; // +0x158
	float m_moveSpeed; // +0x15C
	float m_rollSpeed; // +0x160
	static float m_fYaw;  // 0x00BB421C
	static float m_fPitch;  // 0x00BB42DC
	static float m_fZoom;  // 0x00BB4348
	static float m_fHeight;  // 0x00BB434C
	static float m_fWidth;  // 0x00BB4350
};
