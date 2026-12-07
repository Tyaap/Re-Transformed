#pragma once
// Hand-written (docs/Overrides.csv: hand). What every camera component's update is handed (the original's
// signatures: const SlCameraComponentCommon&): the step, the camera's subject and whether the subject
// changed this frame (the camera resets). SlCameraChase::OnUpdate builds it on the stack
// from its own fields in this order. Assumed: the member names.

class SlCameraSubject;

class SlCameraComponentCommon
{
public:
	float m_dt;                             // +0x0
	const SlCameraSubject* m_pSubject;    // +0x4
	unsigned int m_subjectChanged;          // +0x8 (a reset frame)
};
