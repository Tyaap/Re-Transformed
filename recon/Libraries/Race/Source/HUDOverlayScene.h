#pragma once
#include "HUDOverlay_Text.h"
#include "MsgID.h"
#include "HUDMsgID.h"

namespace HUD { class MsgParam; }

namespace HUD
{
class HUDOverlayScene
{
public:
	virtual ~HUDOverlayScene(); // 0x00814680

	HUDOverlayScene();  // 0x00814570
	static void Create();  // 0x00814590
	static void Destroy();  // 0x008145D0
	void Reset();  // 0x00814600
	void HandleMessage(HUD::MsgID message, const HUD::MsgParam* params, unsigned int paramCount);  // 0x00814610
	void Update(float deltaTime);  // 0x00814640
	void Show();  // 0x00814660
	void Hide();  // 0x00814670

	HUD::HUDOverlay_Text m_text; // +0x4
};
}
