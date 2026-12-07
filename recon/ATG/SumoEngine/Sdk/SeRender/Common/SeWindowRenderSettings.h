#pragma once
// Hand-written. The render settings a window node is made with (SeWindowNodeCreationParams +0x0)
// and keeps (SeWindowNode +0x294): SeWindowNode::Create copies them whole, and the params' and the
// node's constructors both start from these defaults.
struct SeWindowRenderSettings
{
	int m_hasShadowQuality;                 // +0x00 the window's own shadow quality used
	int m_shadowQuality;                    // +0x04 (3)
	unsigned int m_shadowSize;                 // +0x08 (0x400)
	unsigned int m_shadowsEnabled;                 // +0x0C (1)  Guessed: the name.
	int m_scaleTargets;                     // +0x10
	float m_targetScaleX;                   // +0x14
	float m_targetScaleY;                   // +0x18
	int m_noMotionBlur;                     // +0x1C
	int m_noSsao;                           // +0x20

	SeWindowRenderSettings()
		: m_hasShadowQuality(0),
		m_shadowQuality(3),
		m_shadowSize(0x400),
		m_shadowsEnabled(1),
		m_scaleTargets(0),
		m_targetScaleX(1.0f),
		m_targetScaleY(1.0f),
		m_noMotionBlur(0),
		m_noSsao(0)
	{
	}
};
typedef char SeWindowRenderSettings_SizeCheck[sizeof(SeWindowRenderSettings) == 0x24 ? 1 : -1];
