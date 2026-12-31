#pragma once

class WaterFloaterData;
namespace SlSimdMath { class SlMatrix4; }

class WaterFloaterHandle
{
public:
	void Create();  // 0x004EC0E0
	void Destroy();  // 0x004EC100
	void Reset();  // 0x004EC120
	bool Update(SlSimdMath::SlMatrix4& matrix, unsigned int flags);  // 0x004EC130

	WaterFloaterData* m_pData; // +0x0
};
