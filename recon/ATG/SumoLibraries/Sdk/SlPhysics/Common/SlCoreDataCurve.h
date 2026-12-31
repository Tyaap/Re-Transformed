#pragma once

class SlCoreDataCurve
{
public:
	SlCoreDataCurve& operator=(const SlCoreDataCurve& other);  // 0x00432C80
	virtual ~SlCoreDataCurve();
	virtual void OnInitialise() {}
	float GetSplineValue(float x) const;  // 0x004AC990
	SlCoreDataCurve();  // 0x00432BC0
	void SetNullData();  // 0x00432CC0
	void Reserve(unsigned int count);  // 0x00432D10
	void Initialise(unsigned int count, const float* samples);  // 0x00432DC0
	void SetXLimits(float minimum, float maximum);  // 0x00432EA0
	void GetYLimits(float& minimum, float& maximum) const;  // 0x00432EE0
	float GetValue(float x) const;  // 0x004A59F0

	float* m_pSamples; // +0x4
	int m_usingDefault; // +0x8
	unsigned int m_capacity; // +0xC
	unsigned int m_count; // +0x10
	float m_fXMax; // +0x14
	float m_fXMin; // +0x18
	float m_fYScale; // +0x1C
	float m_fXStep; // +0x20
	float m_fInvXStep; // +0x24
};
