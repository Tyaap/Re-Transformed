#pragma once
#include "CSizedStringGen.h"
#include "HUDObject.h"
#include "HUDObjectID.h"

namespace HUD
{
class HUDObject_Position : public HUD::HUDObject
{
public:
	virtual ~HUDObject_Position(); // 0x00720E30
	virtual void Reset() override; // 0x00720E70
	virtual void Update(float) override; // 0x00720FE0
	virtual void Hide(unsigned int) override; // 0x007210E0
	virtual void Show(unsigned int) override; // 0x00721120
	virtual void Disable() override; // 0x007211B0

	HUDObject_Position(unsigned int index);  // 0x00720CE0
	void StartNewLap(unsigned int lap);  // 0x007211F0
	void SetLapProgress(unsigned int lap, float progress);  // 0x00721380
	void SetPositionString(CSizedStringGen& string, HUD::ObjectID row, unsigned int position) const;  // 0x00721410
	void SetPosition(unsigned int position);  // 0x00721500

	CSizedStringGen m_positionString; // +0x2C
	CSizedStringGen m_previousString; // +0x40
	CSizedStringGen m_lapString; // +0x54
	unsigned int m_uPosition; // +0x68
	unsigned int m_unknown6C; // +0x6C
	int m_bUpdated; // +0x70
	int m_bShown; // +0x74
};
}
